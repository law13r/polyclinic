#pragma once
#include "lab.h"

// Abstract base class: contains pure virtual methods, so objects of type Person
// cannot be created directly - only Doctor, Nurse and Patient can.
class Person {
private:
	int id;
	std::string name;
	std::string phone;
	std::vector<std::shared_ptr<Appoint>> appoints;
protected:
	// Constructors are protected: they are meant to be called by derived classes only.
	Person(int, std::string_view, std::string_view, const std::vector<std::shared_ptr<Appoint>>&);
	Person(int, std::string_view, std::string_view);
	explicit Person(int);

	// Copying through a base reference would slice the object, so it is
	// available to derived classes only.
	Person(const Person&) = default;
	Person(Person&&) = default;
	Person& operator=(const Person&) = default;
	Person& operator=(Person&&) = default;
public:
	// Virtual destructor: an object of a derived class is destroyed correctly
	// when it is deleted through a pointer/smart pointer to Person.
	virtual ~Person() = default;

	// ---- Polymorphic interface ----
	// Name of the actual type of the object ("Doctor", "Nurse", "Patient").
	virtual std::string getType() const = 0;
	// Prints information about the object; the base version prints the common part,
	// derived classes call it and add their own fields.
	virtual void printInfo(std::ostream&) const;
	// Type-specific calculation: how many minutes of the person's time are taken
	// by scheduled appointments. The rule is different for every derived class.
	virtual int calculateBusyMinutes() const = 0;

	// Number of appointments that already have a patient assigned (not a virtual method).
	std::size_t bookedAppointsCount() const;

	virtual int getID() const;
	virtual std::string getName() const;
	virtual std::string getPhone() const;
	virtual std::vector<std::shared_ptr<Appoint>> getAppoints() const;

	virtual void setID(const int&);
	virtual void setName(std::string_view);
	virtual void setPhone(std::string_view);
	virtual void setAppoints(std::vector<std::shared_ptr<Appoint>>&);

	virtual bool hasNoAppoints() const;
	virtual void writeAppoints() const;
	virtual void delAppoint(std::vector<std::shared_ptr<Appoint>>&, int);
	void sortAppoints();

	friend std::ostream& operator<<(std::ostream& os, const Person& person) {
		os << "Name: " << person.name << " Phone: " << person.phone;
		return os;
	}

	friend std::istream& operator>>(std::istream& is, Person& person) {
		if (std::getline(is >> std::ws, person.name))
			is >> person.phone;
		return is;
	}
	Person& operator+=(std::shared_ptr<Appoint> appoint);
	Person& operator-=(std::shared_ptr<Appoint> appoint);

	friend class Doctor;
	friend class Nurse;
	friend class Patient;
};