#include "TicketFile.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace fs = std::filesystem;

const std::string FILE_HEADER = "Tech Support Ticket Tracker 2";
const std::string LEGACY_FILE_HEADER = "Tech Support Ticket Tracker 1";

bool loadTickets(const fs::path& fileName, std::vector<Ticket>& tickets,
                 std::string& error)
{
    std::error_code fileError;
    const bool exists = fs::exists(fileName, fileError);
    if (fileError)
    {
        error = "Could not check tickets.txt.";
        return false;
    }
    if (!exists)
    {
        tickets.clear();
        return true;
    }

    // Read every byte, including an unexpected Windows end-of-file character.
    std::ifstream input(fileName, std::ios::binary);
    std::string line;
    std::getline(input, line);
    if (!line.empty() && line.back() == '\r')
    {
        line.pop_back();
    }
    const bool legacyFormat = line == LEGACY_FILE_HEADER;
    if (!input || (!legacyFormat && line != FILE_HEADER))
    {
        error = "Could not read a valid header from tickets.txt.";
        return false;
    }

    const std::string whitespace = " \t\r\n\v\f";
    // Version 1 stored two extra quoted fields before the description.
    const int fieldCount = legacyFormat ? 5 : 3;
    std::vector<Ticket> loadedTickets;
    int lineNumber = 1;
    int lastNumber = 0;
    while (std::getline(input, line))
    {
        ++lineNumber;
        std::istringstream row(line);
        int number = 0;
        int problemType = 0;
        int status = 0;
        std::string fields[5];

        bool valid = static_cast<bool>(row >> number >> problemType >> status);
        for (int field = 0; valid && field < fieldCount; ++field)
        {
            row >> std::ws;
            valid = row.peek() == '"'
                 && static_cast<bool>(row >> std::quoted(fields[field]));
        }
        row >> std::ws;

        const std::string& description = fields[fieldCount - 1];
        const bool legacyFieldsMatch = !legacyFormat
            || (fields[2].empty() && fields[3].empty())
            || (fields[2].find_first_not_of(whitespace) != std::string::npos
                && fields[3].find_first_not_of(whitespace) != std::string::npos);
        if (!valid || !row.eof() || number <= lastNumber
            || problemType < 1 || problemType > static_cast<int>(ProblemType::Other)
            || status < 1 || status > static_cast<int>(Status::Resolved)
            || fields[0].find_first_not_of(whitespace) == std::string::npos
            || fields[1].find_first_not_of(whitespace) == std::string::npos
            || description.find_first_not_of(whitespace) == std::string::npos
            || !legacyFieldsMatch)
        {
            error = "Invalid ticket on line " + std::to_string(lineNumber)
                  + " of tickets.txt.";
            return false;
        }

        const Customer customer(fields[0], fields[1]);
        Ticket ticket(number, customer, static_cast<ProblemType>(problemType), description);
        ticket.setStatus(static_cast<Status>(status));
        loadedTickets.push_back(ticket);
        lastNumber = number;
    }
    if (input.bad() || !input.eof())
    {
        error = "Could not finish reading tickets.txt.";
        return false;
    }

    tickets.swap(loadedTickets);
    return true;
}

bool saveTickets(const fs::path& fileName, std::vector<Ticket>& tickets,
                 std::vector<Ticket>& updatedTickets)
{
    fs::path tempFile = fileName;
    tempFile.replace_extension(".tmp");
    std::ofstream output(tempFile, std::ios::binary);
    if (!output)
    {
        std::cout << "Save failed. Could not open tickets.tmp for writing. "
                  << "No changes were made.\n";
        return false;
    }

    output << FILE_HEADER << '\n';
    for (const Ticket& ticket : updatedTickets)
    {
        output << ticket.getNumber() << ' '
               << static_cast<int>(ticket.getProblemType()) << ' '
               << static_cast<int>(ticket.getStatus()) << ' '
               << std::quoted(ticket.getCustomer().getId()) << ' '
               << std::quoted(ticket.getCustomer().getName()) << ' '
               << std::quoted(ticket.getDescription()) << '\n';
    }
    output.close();

    std::string error;
    std::error_code fileError;
    if (output)
    {
        // Replace the old file before accepting the new ticket list in memory.
        fs::rename(tempFile, fileName, fileError);
        if (!fileError)
        {
            tickets.swap(updatedTickets);
            return true;
        }
        error = "Could not replace tickets.txt.";
    }
    else
    {
        error = "Could not finish writing tickets.tmp.";
    }

    fs::remove(tempFile, fileError);
    std::cout << "Save failed. " << error << " No changes were made.\n";
    return false;
}
