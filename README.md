1.Library Book Management System
C Programming Mini Hackathon — Problem 2

2. Problem Statement------
Create a program to maintain a small collection of library books and track their availability.
Requirements:
- Store the book ID, title, and availability status for at least 10 books.
- Display all books and search for a book using its ID.
- Allow books to be issued and returned.
- Prevent a book from being issued if it is already issued.
Expected output: A book list, search results, and updated availability status.
------- Proposed Solution---------
  The Library Book Management System is a menu-driven C program that helps manage books and student borrowing.
  It has separate administrator and student menus, stores records in a binary file, tracks who borrowed each book, sets return deadlines, and calculates overdue fines.
-We developed a menu-driven Library Book Management System in C.
- It stores each book's ID, title, author, and issue status.
 -Users can add books, view the collection, search by ID, issue books, and return books.
 -The program uses file handling to save records in (books.dat), so records can be loaded the next time the program starts.

------- Project and Team Details------
 Project Title --Library Book Management System 
 Team Name --Self and Syntax 
 Batch -- 13 
 Team Member 1 -- Hetarth Barot 
 Team Member 2 -- Anshul Chaurasia 
 Team Member 3 -- Pragati 
 Programming Language -- C

-----------Objectives----------
-Maintain a small digital library with book IDs, titles, authors, and availability.
-Search and display books quickly by their ID.
-Prevent duplicate IDs and prevent a book from being issued twice.
-Track borrowed books using a student's name and SAP ID.
-Restrict each SAP ID to a maximum of three simultaneously issued books.
-Set a 14-day loan period and calculate late-return fines.
-Save book records between program runs.
-Give administrators separate book-management options.
----------- Main Features-------------
1. Admin login - Enter `admin` as the name and the configured password. 
2. Student login - Enter a name and a positive numeric SAP ID. 
3. Add book - Admin can add a book with a unique ID, title, and author. 
4. Delete book - Admin can delete a book only if it is not issued. 
5. Display/search - Both roles can view books and search by ID; admin sees borrower information. 
6. Issue book - Students can issue available books, up to 3 per SAP ID. 
7. Return book - Only the same SAP ID that issued a book can return it. 
8. My Issued Books - Shows the logged-in student's loans and current fines. 
9. Due date - Sets a return deadline 14 calendar days ahead, at 11:59:59 PM local time. 
10. Fine - Charges Rs. 5 per started 24-hour period after the due date. 
11. Sort - Sorts books by title (alphabetically) or ID (ascending). 
12. File storage - Saves and loads records in `books.dat`. 
   
---------Algorithm / Pseudocode---------
START
Load saved book records from books.dat, if present
Ask user for name
IF name is "admin":
    Ask for admin password
    IF password is correct:
        REPEAT admin menu until Logout:
            Add / Display / Search / Delete / Sort books
    ELSE display wrong password
ELSE:
    Ask for SAP ID
    IF SAP ID is not a positive integer: stop
    REPEAT student menu until Exit:
        Display / Search / Issue / Return / My Issued Books / Sort
        IF issuing a book:
            Count books issued to current SAP ID
            IF count >= 3: reject request
            ELSE find book by ID
                IF already issued: reject request
                ELSE mark issued, save student details,
                     set due date and save records
        IF returning a book:
            Find book by ID
            IF not issued: reject request
            ELSE IF borrowed by a different SAP ID: reject request
            ELSE calculate fine, clear borrower details,
                 mark available and save records
END
    
---------- Program Logic and Implementation--------------------
1. Login System: The program starts with separate Admin and Student login options using a password or SAP ID.
2. Book Data Storage: Uses structures and arrays to store up to 50 books with their ID, title, author, availability, and issue details.
3. Admin Operations: The admin can add, delete, search, display, and sort books using a menu-driven system.
4. Student Operations: Students can search, display, issue, return, and view their issued books.
5. Book Issuing: Checks book availability and allows each student to issue a maximum of 3 books at a time.
6. Due Date Calculation: Uses the time.h library to automatically set a return date 14 days after issuing a book.
7. Fine Calculation: Calculates a late fine of ₹5 per day when a book is returned after its due date.
8. Book Returning: Verifies the student's SAP ID, calculates any fine, and updates the book's availability status.
9. Sorting and Searching: Uses linear search to find books by ID and bubble sort to arrange books by title or ID.
10. File Handling: Uses fread() and fwrite() to save and load book records permanently through the books.dat file.
11. Functions and Conditions: Uses functions, loops, and if-else statements to perform operations and prevent invalid actions.
12. Menu-Driven Interface: Uses switch-case and do-while loops to provide an interactive console-based system.
Overall: The system combines C programming concepts to automate library operations, track book availability, manage student borrowing, and calculate late fines.

--------------- C programming concepts used-------------------------
-Structures: struct Book groups information about each book and its borrower.
-Arrays: books[50] stores multiple book records.
-Functions: The program is divided into reusable tasks such as addBook(), issueBook(), and returnBook().
-Loops: for loops search, count, and sort; do...while repeats menus.
-Conditional statements: if, else, and switch handle choices and validation.
-File handling: fopen(), fread(), fwrite(), and fclose() save and load binary data.
-Strings: strcmp() compares text and strcpy() copies the student's name.
-Date and time: time(), localtime(), mktime(), strftime(), and difftime() handle deadlines and fines.
-Macros: #define MAX_BOOKS 50, LOAN_DAYS 14, and FINE_PER_DAY 5 define constants.
-Standard libraries: <stdio.h>, <string.h>, and <time.h>.

-------- How to Compile and Execute the program -----------
Requirements: A C compiler such as GCC, and a terminal or C development environment.
1.  Install a C Compiler: Install GCC or MinGW to compile the C program.
2. Open VS Code: Open Visual Studio Code and create a C source file.
3. Save the Code: Save the program as library.c.
4. Open Terminal: Open the terminal in VS Code using Ctrl + ~.
5. Compile the Program: Enter the following command:
   gcc library.c -o library
6. Run the Program: Execute the compiled program:
   .\library.exe
7. Login: Enter admin and the password for admin access, or enter a student name and SAP ID.
8. Select Operations: Choose options from the menu to add, search, issue, return, or display books.
9. Save Data: The program automatically saves book records in the books.dat file.
10. Exit: Select 0 to exit the menu.
Result: The program successfully manages library books through a menu-driven interface and stores records for future use.
-------sample test cases----------
   
========== LIBRARY LOGIN ==========
Enter Name: Pragati
Enter SAP ID: 12345

Student Login Successful!

========== LIBRARY MENU ==========

Hello Prachi
SAP ID: 12345
Books Issued: 0/3

1. Display Books
2. Search Book
3. Issue Book
4. Return Book
5. My Issued Books
6. Sort Books
0. Exit
Enter choice: 3

You have issued 0/3 books.
Enter Book ID to issue: 101

Book issued successfully!
Due Date: DD-MM-YYYY
Loan period: 14 days
Fine for late return: Rs. 5 per day
You have now issued 1/3 books.



   
