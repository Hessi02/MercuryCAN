# MercuryCAN
An easy-to-use C++23 CAN library optimized for the AT90CAN128 microcontroller.

## Driver selection

Select the driver with the CMake cache variable `DRIVER_SYS`:

- `AT90CAN128` selects the AVR CAN controller (default).
- `Mock` selects the test driver.
- `SocketCAN` is reserved as a recognized option; its driver is not implemented yet.

For example, configure the mock build with `cmake --preset mock`.

<p align="center">
    <img src="res/icons/logo.png" alt="MercuryCAN" width="180">
</p>

## Usage

This library offers classes for receiving and transmitting CAN frames. The following examples show the general use of these classes. Both classes can be used independently of one another. Nevertheless, only one instance of each respective class should exist.

### Transmitting

For transmission, variables are initialized on the stack or heap. Under no circumstances may this memory be deallocated during usage. By passing an identifier and one ore multiple signal data variables, a single-shot frame can be constructed:

```cpp
void sendXAxisData(volatile short xAcc, volatile short yAcc) {
    // BO_ 16 accelerations: 4 Vector__XXX
	//   SG_ xAcc :  0|16@1- (1,0) [0|32000] "mg" Vector__XXX
	//   SG_ yAcc : 16|16@1- (1,0) [0|32000] "mg" Vector__XXX

    MercuryCAN::Model::Runtime::Frame accelerations(
        0x10,
        &xAcc,
        &yAcc
    );

    static MercuryCAN::Controller::Transmitter tx; 
    tx.sendFrame(accelerations);
}
```

In combination with timing information, these constructor parameters form a cyclic frame. Cyclic frames can then be assigned to the transmitter. The following example shows a 100 Hz frame transmission:

```cpp
int main(void) {
    volatile double voltage = 0.0;
    volatile double current = 0.0;

    // BO_ 18 powerMeasures: 8 Vector__XXX
	//   SG_ voltage :  0|32@1- (1,0) [0|80] "V" Vector__XXX
	//   SG_ current : 32|32@1- (1,0) [0|10] "A" Vector__XXX
    
    MercuryCAN::Model::Runtime::CyclicFrame powerMeasures{
        0x12,
        10,
        &voltage,
        &current
    };

    MercuryCAN::Controller::Transmitter tx;
    tx.addCyclicFrame(powerMeasures);

    while (true) {
        voltage = measureVoltage();
        current = measureCurrent();
    }
}
```

For small, short-running tasks, a synchronous callback can be linked to a so-called signal.

The following example shows a complete initialization for a temperature sensor:

```cpp
int main(void) {
    volatile int16_t temperature = 0;
    volatile uint8_t rollingCtr  = 0;

    // BO_ 256 measurement: 3 Vector__XXX
    //   SG_ temperature : 7|16@0- (0.01,0) [-20|80] "°C" Vector__XXX
    //   SG_ rollingCtr  : 16|8@1+ (1,0) [0|0] "" Vector__XXX
    
    MercuryCAN::Model::Runtime::CyclicFrame measurement(
        0x100,         
        100,          
        &temperature,
        &rollingCtr
    );

    SignalSlot::MetaObject::connect(
        &measurement,
        &MercuryCAN::Model::Runtime::Frame::preSend,
        +[](unsigned long) {
            static Sensor sensor;
            temperature = sensor.readTemperature();
        }
    );

    SignalSlot::MetaObject::connect(
        &measurement,
        &MercuryCAN::Model::Runtime::Frame::sent,
        +[](unsigned long) {
            rollingCtr += 1;
        }
    );

    MercuryCAN::Controller::Transmitter tx; 
    tx.addCyclicFrame(measurement);
        
    auto& driver = MercuryCAN::Driver::DriverInterface::getInstance();
    driver.enterIdleSleep();
}
```

### Receiving

The receiving process initially proceeds analogously to the sending process. However, the timing information is derived from the CAN peer and is therefore superfluous as a parameter; consequently, it will likely be removed from the signature. Here, too, it is important that the passed memory region is not deallocated. 

As with the transmitter, cyclic frames can also be received. The transmitter and receiver can be conveniently used together and, for example, access shared memory areas.

A simple reception routine can be structured as follows:

```cpp
int main(void) {
    volatile unsigned short value = 0;
    
    // BO_ 1 peerFrame : 2 Vector__XXX
    //   SG_ peerValue : 16|0@1+ (1,0) [0|0] "" Vector__XXX
    
    MercuryCAN::Model::Runtime::CyclicFrame peerFrame(
        0x01,
        1,
        &value
    );

    // BO_ 2 repeatedFrame : 2 Vector__XXX
    //   SG_ repeatedValue : 16|0@1+ (1,0) [0|0] "" Vector__XXX
    
    MercuryCAN::Model::Runtime::CyclicFrame repeatedFrame(
        0x02,
        1,
        &value
    );
    
    MercuryCAN::Controller::Receiver rx;
    rx.addCyclicFrame(peerFrame);

    MercuryCAN::Controller::Transmitter tx;
    tx.addCyclicFrame(repeatedFrame);

    auto& driver = MercuryCAN::Driver::DriverInterface::getInstance();
    driver.enterIdleSleep();
}
```

A single-shot frame is available to the user here as well. The respective method waits synchronously until a frame update occurs or the specified timeout expires. A potential asynchronous implementation is a subject for future development.

The example below shows such an implementation:

```cpp
bool awaitTorqueMeasurement(volatile long& torque) {
    // BO_ 9 trqMeas : 4 Vector__XXX
	//   SG_ torque : 0|32@1- (0.001,0) [0|75] "Nm" Vector__XXX
    
    MercuryCAN::Model::Runtime::Frame trqMeas(
        0x09,
        &torque
    );

    static Receiver rx;
    return rx.awaitFrame(trqMeas, 10);
}
```

Signals—such as those triggered upon the receipt of a frame—are also available here for callbacks. These callbacks might also be a method:

```cpp
class TemperatureConverter : public SignalSlot::MetaObject
{
public:
    double temperatureC;
    double temperatureF;

    void onTemperatureReceived(uint32_t) {
        temperatureF = temperatureC * 9 / 5 + 32;
    }
};

int main(void) {
    TemperatureConverter conv;
    
    // BO_ 10 measurement : 4 Vector__XXX
    //   SG_ temperature : 0|32@1- (1,0) [-10|50] "°C" Vector__XXX
    
    MercuryCAN::Model::Runtime::CyclicFrame measRxFrame(
        0x0a,
        100,
        &conv.temperatureC
    );   
 
    SignalSlot::MetaObject::connect(
        &measRxFrame,
        &MercuryCAN::Model::Runtime::Frame::received,
        &conv,
        &TemperatureConverter::onTemperatureReceived
    );

    Receiver rx;
    rx.addCyclicFrame(measRxFrame);

    while (true) {
        std::cout << conv.temperatureC << " °C => " << conv.temperatureF << " °F" << std::endl;
        _delay_ms(1);
    }
}
```

Defining frames directly in code keeps embedded CAN communication straightforward: describe the frame layout, bind the relevant signal variables, and add each frame to a transmitter or receiver. When your network is already described in a DBC file, MercuryCAN can use that database to build frames while preserving the same transmitter and receiver workflow. The next section shows how to embed a DBC file and create frames from it.

### Embedding a DBC file

Use `embed_dbc` in CMake to add a preprocessor definition to the target. Its
third argument is the macro name; use that name directly in the source as the
DBC text string literal:

```cmake
embed_dbc(my_target ${CMAKE_CURRENT_SOURCE_DIR}/database.dbc DBC)
```

```cpp
volatile uint8_t relayControlValue = 0;

void updateRelayOutputs(uint32_t) {
    PORTA = relayControlValue;
}

int main(void) {
    constexpr MercuryCAN::Model::Configuration::Database dbc(DBC);

    // BO_ 54 RelayControl: 1 Vector__XXX
    //   SG_ Relay_0 : 0|1@1- (1,0) [0|1] "" Vector__XXX
    //   SG_ Relay_1 : 1|1@1- (1,0) [0|1] "" Vector__XXX
    //   SG_ Relay_2 : 2|1@1- (1,0) [0|1] "" Vector__XXX
    //   SG_ Relay_3 : 3|1@1- (1,0) [0|1] "" Vector__XXX
    //   SG_ Relay_4 : 4|1@1- (1,0) [0|1] "" Vector__XXX
    //   SG_ Relay_5 : 5|1@1- (1,0) [0|1] "" Vector__XXX
    //   SG_ Relay_6 : 6|1@1- (1,0) [0|1] "" Vector__XXX
    //   SG_ Relay_7 : 7|1@1- (1,0) [0|1] "" Vector__XXX

    MercuryCAN::Model::Runtime::CyclicFrame relayControl =
        dbc.buildCyclicMessage(
            "RelayControl", 
            &relayControlValue
        );

    SignalSlot::MetaObject::connect(
        &relayControl,
        &MercuryCAN::Model::Runtime::Frame::received,
        &updateRelayOutputs
    );

    MercuryCAN::Controller::Receiver rx;
    rx.addCyclicFrame(relayControl);
}
```

The DBC text is available to constant expressions, so database lookups can be
validated during compilation with `static_assert`.