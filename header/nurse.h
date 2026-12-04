#pragma once
#include "lab.h"
#include "person.h"
#include "doctor.h"

class Nurse : public Person {
private:
	std::string office;
	std::weak_ptr<Doctor> connectedDoc;
	static constexpr int PROCEDURE_MINUTES = 15;
	static constexpr int ASSIST_MINUTES = 10;
public:
	Nurse(int, std::string_view, std::string_view, std::string_view, std::shared_ptr<Doctor>, const std::vector<std::shared_ptr<Appoint>>&);
	Nurse(int, std::string_view, std::string_view, std::string_view, std::shared_ptr<Doctor>);
	Nurse(int, std::string_view, std::string_view, std::string_view, const std::vector<std::shared_ptr<Appoint>>&);
	Nurse(int, std::string_view, std::string_view, std::string_view);
	explicit Nurse(int);

	std::string getOffice() const;
	std::shared_ptr<Doctor> getDoctor() const;

	void setOffice(std::string_view);
	void setDoctor(std::shared_ptr<Doctor>);

	bool hasDoctor() const;
	void setPatient(const int&, std::shared_ptr<Patient>);

	std::string getType() const override;
	void printInfo(std::ostream&) const override;
	// Own booked procedures plus assisting the connected doctor at each of his booked appointments.
	int calculateBusyMinutes() const override;
};