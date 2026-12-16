#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <limits>
#include <optional>
#include <sstream>
#include "TicketFile.h"

using namespace std;
namespace fs = std::filesystem;

const int MAX_TICKET_NUMBER = numeric_limits<int>::max();
const int NUMBER_WIDTH = 11;
const int STATUS_WIDTH = 11;
const int PROBLEM_WIDTH = 14;
const int CUSTOMER_WIDTH = 27;
const int CONSOLE_WIDTH = NUMBER_WIDTH + STATUS_WIDTH + PROBLEM_WIDTH
                        + CUSTOMER_WIDTH + 13;
const int DETAIL_LABEL_WIDTH = 17;

optional<int> readNumber(const string& prompt, int minimum, int maximum)
{
    string line;
    cout << prompt;
    while (getline(cin, line))
    {
        istringstream input(line);
        int value;
        if (input >> value)
        {
            input >> ws;
            if (input.eof() && value >= minimum && value <= maximum)
            {
                return value;
            }
        }
        cout << "Enter a whole number from " << minimum << " to "
             << maximum << ".\n" << prompt;
    }
    return nullopt;
}

void createTicket(vector<Ticket>& tickets, const fs::path& fileName)
{
    if (!tickets.empty() && tickets.back().getNumber() == MAX_TICKET_NUMBER)
    {
        cout << "No more ticket numbers are available.\n";
        return;
    }

    const string prompts[] = {"Customer ID: ", "Customer name: ", "Description: "};
    const string whitespace = " \t\r\n\v\f";
    string answers[3];
    for (size_t index = 0; index < size(prompts); ++index)
    {
        while (true)
        {
            cout << prompts[index];
            string answer;
            if (!getline(cin, answer))
            {
                return;
            }

            const size_t first = answer.find_first_not_of(whitespace);
            if (first != string::npos)
            {
                answers[index] = answer.substr(first,
                    answer.find_last_not_of(whitespace) - first + 1);
                break;
            }
            cout << "This field is required.\n";
        }
    }

    const int lastProblem = static_cast<int>(ProblemType::Other);
    for (int choice = 1; choice <= lastProblem; ++choice)
    {
        cout << choice << ". " << PROBLEM_NAMES[choice - 1] << '\n';
    }
    const auto problemType = readNumber("Problem type: ", 1, lastProblem);
    if (!problemType)
    {
        return;
    }

    const int number = tickets.empty() ? 1 : tickets.back().getNumber() + 1;
    const Customer customer(answers[0], answers[1]);
    vector<Ticket> updatedTickets = tickets;
    updatedTickets.emplace_back(number, customer,
                                static_cast<ProblemType>(*problemType), answers[2]);
    if (saveTickets(fileName, tickets, updatedTickets))
    {
        cout << "Created ticket #" << number << ".\n";
    }
}

void viewOrUpdateTicket(vector<Ticket>& tickets, const fs::path& fileName)
{
    const auto number = readNumber("Ticket number: ", 1, MAX_TICKET_NUMBER);
    if (!number)
    {
        return;
    }

    size_t index = 0;
    while (index < tickets.size() && tickets[index].getNumber() != *number)
    {
        ++index;
    }
    if (index == tickets.size())
    {
        cout << "Ticket #" << *number << " was not found.\n";
        return;
    }

    const Ticket& ticket = tickets[index];
    const string title = "Ticket #" + to_string(ticket.getNumber());
    const string rule(CONSOLE_WIDTH, '=');
    cout << '\n' << rule << '\n'
         << string((CONSOLE_WIDTH - title.size()) / 2, ' ') << title << '\n'
         << rule << '\n';
    cout << left
         << "  " << setw(DETAIL_LABEL_WIDTH) << "Status"
         << " : " << STATUS_NAMES[static_cast<int>(ticket.getStatus()) - 1] << '\n'
         << "  " << setw(DETAIL_LABEL_WIDTH) << "Problem type"
         << " : " << PROBLEM_NAMES[static_cast<int>(ticket.getProblemType()) - 1] << '\n'
         << "  " << setw(DETAIL_LABEL_WIDTH) << "Customer ID"
         << " : " << ticket.getCustomer().getId() << '\n'
         << "  " << setw(DETAIL_LABEL_WIDTH) << "Customer name"
         << " : " << ticket.getCustomer().getName() << '\n'
         << "  " << setw(DETAIL_LABEL_WIDTH) << "Description"
         << " : " << ticket.getDescription() << '\n' << right;

    cout << "\n0. Back to menu\n";
    const int lastStatus = static_cast<int>(Status::Resolved);
    for (int choice = 1; choice <= lastStatus; ++choice)
    {
        cout << choice << ". " << STATUS_NAMES[choice - 1] << '\n';
    }

    const auto status = readNumber("New status (0 to go back): ", 0, lastStatus);
    if (!status || *status == 0)
    {
        return;
    }

    vector<Ticket> updatedTickets = tickets;
    updatedTickets[index].setStatus(static_cast<Status>(*status));
    if (saveTickets(fileName, tickets, updatedTickets))
    {
        cout << "Ticket #" << *number << " is now " << STATUS_NAMES[*status - 1] << ".\n";
    }
}

int main()
{
    // Use the executable's folder even when launched from another directory.
    constexpr DWORD PATH_BUFFER_SIZE = 32768;
    wchar_t programPath[PATH_BUFFER_SIZE];
    const DWORD length = GetModuleFileNameW(nullptr, programPath, PATH_BUFFER_SIZE);
    if (length == 0 || length >= PATH_BUFFER_SIZE)
    {
        cerr << "Startup error: Could not find the program folder.\n";
        cout << "Press Enter to close.\n";
        cin.get();
        return 1;
    }
    const fs::path folder = fs::path(programPath).parent_path();
    const fs::path fileName = folder / "tickets.txt";
    const fs::path lockFile = folder / "tickets.lock";
    vector<Ticket> tickets;
    string error;

    // An exclusive handle keeps two copies from saving over each other.
    const HANDLE lock = CreateFileW(lockFile.c_str(),
                                    GENERIC_READ | GENERIC_WRITE | DELETE, 0,
                                    nullptr, OPEN_ALWAYS,
                                    FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE,
                                    nullptr);
    if (lock == INVALID_HANDLE_VALUE)
    {
        const DWORD lockError = GetLastError();
        error = lockError == ERROR_SHARING_VIOLATION || lockError == ERROR_LOCK_VIOLATION
              ? "The tracker is already open in this folder."
              : "Could not lock the data folder. Check that it is writable.";
    }
    else if (!loadTickets(fileName, tickets, error))
    {
        CloseHandle(lock);
        error += " The data file was left unchanged.";
    }
    if (!error.empty())
    {
        cerr << "Startup error: " << error << '\n';
        cout << "Press Enter to close.\n";
        cin.get();
        return 1;
    }

    const string title = "Tech Support Ticket Tracker";
    const string titleRule(CONSOLE_WIDTH, '=');
    const string menuRule(CONSOLE_WIDTH, '-');
    const int menuColumnWidth = CONSOLE_WIDTH / 2;
    cout << '\n' << titleRule << '\n'
         << string((CONSOLE_WIDTH - title.size()) / 2, ' ') << title << '\n'
         << titleRule << "\nTickets loaded: " << tickets.size() << '\n';

    while (cin)
    {
        cout << '\n' << menuRule << '\n' << left
             << setw(menuColumnWidth) << "  1. Create a ticket"
             << "3. View or update a ticket\n"
             << setw(menuColumnWidth) << "  2. List tickets"
             << "0. Exit\n" << right << menuRule << '\n';
        const auto choice = readNumber("Choice: ", 0, 3);
        if (!choice || *choice == 0)
        {
            break;
        }

        switch (*choice)
        {
            case 1:
                createTicket(tickets, fileName);
                break;
            case 2:
            {
                if (tickets.empty())
                {
                    cout << "No tickets yet.\n";
                    break;
                }

                const string rule = "+" + string(NUMBER_WIDTH + 2, '-')
                                  + "+" + string(STATUS_WIDTH + 2, '-')
                                  + "+" + string(PROBLEM_WIDTH + 2, '-')
                                  + "+" + string(CUSTOMER_WIDTH + 2, '-') + "+\n";
                cout << '\n' << rule << left
                     << "| " << setw(NUMBER_WIDTH) << "Ticket"
                     << " | " << setw(STATUS_WIDTH) << "Status"
                     << " | " << setw(PROBLEM_WIDTH) << "Problem type"
                     << " | " << setw(CUSTOMER_WIDTH) << "Customer" << " |\n" << rule;

                for (const Ticket& ticket : tickets)
                {
                    string name = ticket.getCustomer().getName();
                    replace(name.begin(), name.end(), '\t', ' ');
                    if (name.size() > CUSTOMER_WIDTH)
                    {
                        name = name.substr(0, CUSTOMER_WIDTH - 3) + "...";
                    }
                    const string number = "#" + to_string(ticket.getNumber());
                    const int status = static_cast<int>(ticket.getStatus());
                    const int problem = static_cast<int>(ticket.getProblemType());
                    cout << "| " << setw(NUMBER_WIDTH) << number
                         << " | " << setw(STATUS_WIDTH) << STATUS_NAMES[status - 1]
                         << " | " << setw(PROBLEM_WIDTH) << PROBLEM_NAMES[problem - 1]
                         << " | " << setw(CUSTOMER_WIDTH) << name << " |\n";
                }
                cout << rule << right;
                break;
            }
            case 3:
                viewOrUpdateTicket(tickets, fileName);
                break;
        }
    }

    cout << "Goodbye.\n";
    CloseHandle(lock);
    return 0;
}
