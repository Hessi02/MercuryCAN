#include <chrono>
#include <thread>

#include <MercuryCAN/controller/receiver.hpp>
#include <MercuryCAN/controller/transmitter.hpp>
#include <MercuryCAN/driver/driverInterface.hpp>
#include <MercuryCAN/model/runtime/cyclicFrame.hpp>

int main(int argc, char** argv) {
	constexpr uint16_t messageIdentifier = 0x1;
	constexpr uint32_t cycleTimeMs = 1;
	volatile uint32_t word;

	MercuryCAN::Model::Runtime::CyclicFrame frame(
		messageIdentifier,
		cycleTimeMs,
		&word
	);

	MercuryCAN::Controller::Transmitter tx;
	tx.addCyclicFrame(frame);	

	std::this_thread::sleep_for(std::chrono::milliseconds(5000));

	return 0;
}
