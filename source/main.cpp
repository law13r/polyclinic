#include "lab.h"
#include "patient.h"
#include "doctor.h"
#include "appoint.h"
#include "storage.h"
#include "logger.h"
#include "PolyclinicException.h"
#include "EndOfInputException.h"

namespace {
	// Data of the very first launch (there is no saved state yet).
	void seedDefaults(SystemState& state) {
		state.patients = {
			std::make_shared<Patient>(0, "Mongol Oleg Vitalievich", "12.2.2009", "80293336769"),
			std::make_shared<Patient>(1, "Zhmyshenko Valerii Albertovich", "4.5.1945", "80331422888"),
			std::make_shared<Patient>(2, "Tsal Vitalii Olegovich", "19.11.1991", "80447773456")
		};
		state.doctors = {
			std::make_shared<Doctor>(0, "Kupitman Ivan Natanovich", "venereologist", "69", "80442282828"),
			std::make_shared<Doctor>(1, "Bykov Andrei Evgenievich", "therapist", "67", "80298870994"),
			std::make_shared<Doctor>(2, "Lobanov Semyon Semyonovich", "therapist", "42", "80333333333")
		};
	}
}

int main() {
	int exitCode = 0;
	bool saveAtExit = true;
	SystemState state;
	logger::info("Program started");

	try {
		if (storage::fileExists(storage::STATE_FILE)) {
			state = storage::load(storage::STATE_FILE);
			std::cout << "State restored from \"" << storage::STATE_FILE << "\".\n";
		}
		else {
			seedDefaults(state);
			logger::info("State file not found: default data created");
			std::cout << "No saved state found, starting with default data.\n";
		}
	}
	catch (const PolyclinicException& error) {
		logger::exception(error);
		std::cout << "Could not restore the saved state: " << error.what() << '\n';
		// the broken file is kept as "<name>.corrupt"; if even that fails, it is not overwritten at exit
		if (storage::backupBrokenFile(storage::STATE_FILE))
			std::cout << "The file was copied to \"" << storage::STATE_FILE << ".corrupt\". Starting with default data.\n";
		else {
			std::cout << "The file could not be copied, so it will not be overwritten. Starting with default data.\n";
			saveAtExit = false;
		}
		state = SystemState{};
		seedDefaults(state);
	}

	try {
		mainMenu(state);
	}
	catch (const EndOfInputException& error) {
		logger::info(error.what());
		std::cout << '\n' << error.what() << ". Program finished.\n";
	}
	catch (const PolyclinicException& error) {
		logger::exception(error);
		std::cout << "Unexpected polyclinic error: " << error.what() << '\n';
		exitCode = 1;
	}
	catch (const std::exception& error) {
		logger::exception(error);
		std::cout << "Unexpected error: " << error.what() << '\n';
		exitCode = 1;
	}

	if (saveAtExit) {
		try {
			storage::save(state, storage::STATE_FILE);
			std::cout << "State saved to \"" << storage::STATE_FILE << "\".\n";
		}
		catch (const std::exception& error) {
			logger::exception(error);
			std::cout << "The state could not be saved: " << error.what() << '\n';
			exitCode = 1;
		}
	}
	logger::info("Program finished");
	return exitCode;
}
