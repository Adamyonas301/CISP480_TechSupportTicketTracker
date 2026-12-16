#ifndef TICKET_H
#define TICKET_H

#include <string>

enum class ProblemType
{
    Hardware = 1,
    Software,
    Network,
    AccountAccess,
    Other
};

enum class Status
{
    Open = 1,
    InProgress,
    Resolved
};

inline constexpr const char* PROBLEM_NAMES[] = {
    "Hardware", "Software", "Network", "Account Access", "Other"
};
inline constexpr const char* STATUS_NAMES[] = {"Open", "In Progress", "Resolved"};

class Customer
{
public:
    Customer(const std::string& id, const std::string& name);

    const std::string& getId() const;
    const std::string& getName() const;

private:
    std::string id;
    std::string name;
};

class Ticket
{
public:
    Ticket(int number, const Customer& customer, ProblemType problemType,
           const std::string& description);

    int getNumber() const;
    const Customer& getCustomer() const;
    ProblemType getProblemType() const;
    const std::string& getDescription() const;
    Status getStatus() const;

    void setStatus(Status status);

private:
    int number;
    Customer customer;
    ProblemType problemType;
    std::string description;
    Status status = Status::Open;
};

#endif
