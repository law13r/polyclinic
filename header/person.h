#pragma once
#include "lab.h"

class Person {
private:
	int id;
	std::string name;
	std::string phone;
	std::vector<std::shared_ptr<Appoint>> appoints;
protected:
	Person(int, std::string_view, std::string_view, const std::vector<std::shared_ptr<Appoint>>&);
	Person(int, std::string_view, std::string_view);
	explicit Person(int);

	Person(const Person&) = default;
	Person(Person&&) = default;
	Person& operator=(const Person&) = default;
	Person& operator=(Person&&) = default;
public:
	virtual ~Person() = default;

	virtual std::string getType() const = 0;
	virtual void printInfo(std::ostream&) const;
	virtual int calculateBusyMinutes() const = 0;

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