#ifndef TICKET_FILE_H
#define TICKET_FILE_H

#include <filesystem>
#include <string>
#include <vector>
#include "Ticket.h"

bool loadTickets(const std::filesystem::path& fileName,
                 std::vector<Ticket>& tickets, std::string& error);
bool saveTickets(const std::filesystem::path& fileName,
                 std::vector<Ticket>& tickets, std::vector<Ticket>& updatedTickets);

#endif
