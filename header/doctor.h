#pragma once
#include "lab.h"
#include "person.h"

class Doctor : public Person {
private:
	std::string speciality;
	std::string office;
	static constexpr int CONSULTATION_MINUTES = 30;
public:
	Doctor(int, const std::string&, const std::string&, const std::string&, std::string_view, const std::vector<std::shared_ptr<Appoint>>&);
	Doctor(int, const std::string&, const std::string&, const std::string&, std::string_view);
	explicit Doctor(int);

	std::string getSpec() const;
	std::string getOffice() const;

	void setSpec(std::string_view);
	void setOffice(std::string_view);

	bool hasPatient(const int&);
	void setPatient(const int&, std::shared_ptr<Patient>);

	std::string getType() const override;
	void printInfo(std::ostream&) const override;
	// Every booked appointment is a consultation of fixed length.
	int calculateBusyMinutes() const override;
};