#pragma once
#include <iostream>
#include <string>
#include <locale>
#include <vector>
#include <optional>
#include <sstream>
#include <chrono>
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <limits>
#include <map>
#include <iomanip>
#include <type_traits>
#include <compare>

class Appoint;
class Person;
class Doctor;
class Nurse;
class Patient;

void mainMenu(std::vector<std::shared_ptr<Patient>>&, std::vector<std::shared_ptr<Doctor>>&, std::vector<std::shared_ptr<Appoint>>&);
void patientMenu();
void doctorMenu();
void adminMenu(std::vector<std::shared_ptr<Patient>>&, std::vector<std::shared_ptr<Doctor>>&, std::vector<std::shared_ptr<Appoint>>&);
void doctorsManagement(std::vector<std::shared_ptr<Doctor>>&, std::vector<std::shared_ptr<Patient>>&, std::vector<std::shared_ptr<Appoint>>&);
void patientsManagement(std::vector<std::shared_ptr<Patient>>&, const std::vector<std::shared_ptr<Appoint>>&);
void printPatients(const std::vector<std::shared_ptr<Patient>>&);
void printDoctors(const std::vector<std::shared_ptr<Doctor>>&);
bool dateisValid(std::string_view);
bool timeisValid(std::string_view);
void write1(const std::shared_ptr<Patient>&);
void write1(const std::shared_ptr<Doctor>&);
void enter1(const std::shared_ptr<Patient>&);
void enter1(const std::shared_ptr<Doctor>&);
void enter(const std::shared_ptr<Patient>&);
void enter(const std::shared_ptr<Doctor>&);
void docAppointManagement(std::shared_ptr<Doctor>&, std::vector<std::shared_ptr<Patient>>&, std::vector<std::shared_ptr<Appoint>>&);
Appoint addAppoint(const std::shared_ptr<Doctor>&);
Appoint scheduleAppoint(const std::shared_ptr<Doctor>&, std::string_view, std::string_view);
bool isBlank(std::string_view);
std::shared_ptr<Patient> createPatient(std::vector<std::shared_ptr<Patient>>&, int);
std::shared_ptr<Doctor> createDoctor(std::vector<std::shared_ptr<Doctor>>&, int);
void removePatient(std::vector<std::shared_ptr<Patient>>&, const std::vector<std::shared_ptr<Appoint>>&, int);
void removeDoctor(std::vector<std::shared_ptr<Doctor>>&, int);
bool patientExist(std::vector<std::shared_ptr<Patient>>&, int);
std::shared_ptr<Patient> findPatient(std::vector<std::shared_ptr<Patient>>&, int);
bool phoneisValid(std::string_view);
bool appointsOverlap(const Appoint&, const std::vector<std::shared_ptr<Appoint>>&);
void polymorphismDemo();
void collectionDemo();
void exceptionDemo();