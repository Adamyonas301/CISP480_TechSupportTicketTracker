#include "Ticket.h"

Customer::Customer(const std::string& id, const std::string& name)
    : id(id), name(name)
{
}

const std::string& Customer::getId() const
{
    return id;
}

const std::string& Customer::getName() const
{
    return name;
}

Ticket::Ticket(int number, const Customer& customer, ProblemType problemType,
               const std::string& description)
    : number(number), customer(customer), problemType(problemType),
      description(description)
{
}

int Ticket::getNumber() const
{
    return number;
}

const Customer& Ticket::getCustomer() const
{
    return customer;
}

ProblemType Ticket::getProblemType() const
{
    return problemType;
}

const std::string& Ticket::getDescription() const
{
    return description;
}

Status Ticket::getStatus() const
{
    return status;
}

void Ticket::setStatus(Status status)
{
    this->status = status;
}
