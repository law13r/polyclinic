#pragma once
#include "lab.h"
#include "person.h"

class Patient : public Person {
private:
	std::string doB;
	static constexpr int VISIT_MINUTES = 20;
public:
	Patient(int, const std::string&, const std::string&, std::string_view, const std::vector<std::shared_ptr<Appoint>>&);
	Patient(int, const std::string&, const std::string&, std::string_view);
	explicit Patient(int);

	std::string getDoB() const;

	void setDoB(std::string_view);

	std::string getType() const override;
	void printInfo(std::ostream&) const override;
	// Every visit takes the same time: registration, waiting and the consultation itself.
	int calculateBusyMinutes() const override;
};