TECH SUPPORT TICKET TRACKER
CISP 480 - Honors Structured Programming
Adam and Lochinbeck

Run on 64-bit Windows
---------------------
1. Right-click the ZIP and select Extract All. Choose a folder you can write to.
2. Open the extracted TechSupportTicketTracker folder and double-click
   TechSupportTicketTracker.exe. A console window opens.
3. Enter a menu number and press Enter. Start with 1 to create a ticket,
   or 2 to list tickets. Option 3 asks for the ticket number and shows the
   details. From that screen, pick Open, In Progress, or Resolved, or
   press 0 to return to the menu. Press 0 on the main menu to exit.

No compiler is needed to run the included executable. To run it from
PowerShell with the extracted folder open, use .\TechSupportTicketTracker.exe

Ticket data
-----------
The tracker starts empty. It creates tickets.txt next to the executable
when the first ticket is saved, then reads it the next time you run.
Keep tickets.txt with the program to reuse the records. Open only one copy
at a time per folder. To back up your tickets, exit the program and copy
tickets.txt to a safe location.

The tracker can open tickets.txt from the previous version. The next
successful change saves the records in the current customer-only format.

Rebuild from source (optional)
------------------------------
Open a terminal in this folder with 64-bit MinGW-w64 g++ on your PATH.
Run this command as one line, then launch the newly built executable.

g++ -std=c++17 -Wall -Wextra -Wpedantic -O2 -static main.cpp Ticket.cpp TicketFile.cpp -o TechSupportTicketTracker.exe
