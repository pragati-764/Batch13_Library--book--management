#include <stdio.h>
#include <string.h>
#include <time.h>

#define MAX_BOOKS 50
#define LOAN_DAYS 14
#define FINE_PER_DAY 5

struct Book
{
    int id;
    char title[50];
    char author[50];
    int issued;
    int studentSap;
    char studentName[50];
    time_t dueDate;
};

struct Book books[MAX_BOOKS];
int count = 0;

// --------------------------------------------------
// CREATE DUE DATE
// --------------------------------------------------

time_t createDueDate()
{
    time_t now = time(NULL);
    struct tm d = *localtime(&now);

    d.tm_mday += LOAN_DAYS;
    d.tm_hour = 23;
    d.tm_min = 59;
    d.tm_sec = 59;

    return mktime(&d);
}


// --------------------------------------------------
// DISPLAY DUE DATE
// --------------------------------------------------

void showDueDate(time_t dueDate)
{
    struct tm *d;
    char date[30];

    if (dueDate == 0)
    {
        printf("Due Date: Not set\n");
        return;
    }

    d = localtime(&dueDate);

    if (d != NULL)
    {
        strftime(date, sizeof(date), "%d-%m-%Y", d);
        printf("Due Date: %s\n", date);
    }
}


// --------------------------------------------------
// CALCULATE LATE FINE
// --------------------------------------------------

int calculateFine(time_t dueDate)
{
    time_t now = time(NULL);
    double secondsLate = difftime(now, dueDate);
    int lateDays;

    if (dueDate == 0 || secondsLate <= 0)
    {
        return 0;
    }

    lateDays = (int)(secondsLate / 86400);

    if (secondsLate > lateDays * 86400)
    {
        lateDays++;
    }

    return lateDays * FINE_PER_DAY;
}


// --------------------------------------------------
// DISPLAY DUE DATE AND CURRENT FINE
// --------------------------------------------------

void showDueInfo(time_t dueDate)
{
    int fine;

    showDueDate(dueDate);
    fine = calculateFine(dueDate);

    if (fine > 0)
    {
        printf("Status: OVERDUE\n");
        printf("Current Fine: Rs. %d\n", fine);
    }
    else
    {
        printf("Current Fine: Rs. 0\n");
    }
}


// --------------------------------------------------
// SAVE BOOKS
// --------------------------------------------------

void saveBooks()
{
    FILE *fp = fopen("books.dat", "wb");

    if (fp == NULL)
    {
        printf("Error saving data!\n");
        return;
    }

    fwrite(&count, sizeof(count), 1, fp);
    fwrite(books, sizeof(struct Book), count, fp);

    fclose(fp);
}


// --------------------------------------------------
// LOAD BOOKS
// --------------------------------------------------

void loadBooks()
{
    FILE *fp = fopen("books.dat", "rb");

    if (fp == NULL)
    {
        count = 0;
        return;
    }

    if (fread(&count, sizeof(count), 1, fp) != 1 || count < 0 || count > MAX_BOOKS)
    {
        count = 0;
        fclose(fp);
        printf("Invalid data file! Starting with an empty library.\n");
        return;
    }

    if (fread(books, sizeof(struct Book), count, fp) != (size_t)count)
    {
        count = 0;
        fclose(fp);
        printf("Incomplete data file! Starting with an empty library.\n");
        return;
    }

    fclose(fp);
}


// --------------------------------------------------
// COUNT BOOKS ISSUED BY A STUDENT
// --------------------------------------------------

int countIssuedBooks(int sap)
{
    int total = 0;

    for (int i = 0; i < count; i++)
    {
        if (books[i].issued == 1 && books[i].studentSap == sap)
        {
            total++;
        }
    }

    return total;
}


// --------------------------------------------------
// ADD BOOK - ADMIN ONLY
// --------------------------------------------------

void addBook()
{
    int flag = 0;

    if (count >= MAX_BOOKS)
    {
        printf("Library is full!\n");
        return;
    }

    printf("Enter Book ID: ");
    if (scanf("%d", &books[count].id) != 1)
    {
        printf("Invalid ID!\n");
        while (getchar() != '\n');
        return;
    }

    for (int i = 0; i < count; i++)
    {
        if (books[i].id == books[count].id)
        {
            flag = 1;
            printf("ID already exists!\n");
            break;
        }
    }

    if (flag == 0)
    {
        printf("Enter Title: ");
        scanf(" %49[^\n]", books[count].title);

        printf("Enter Author: ");
        scanf(" %49[^\n]", books[count].author);

        books[count].issued = 0;
        books[count].studentSap = 0;
        books[count].studentName[0] = '\0';
        books[count].dueDate = 0;

        count++;
        saveBooks();

        printf("Book added successfully!\n");
    }
}


// --------------------------------------------------
// DELETE BOOK - ADMIN ONLY
// --------------------------------------------------

void deleteBook()
{
    int id;
    int found = 0;

    printf("Enter Book ID to delete: ");
    scanf("%d", &id);

    for (int i = 0; i < count; i++)
    {
        if (books[i].id == id)
        {
            found = 1;

            if (books[i].issued == 1)
            {
                printf("Cannot delete this book because it is currently issued.\n");
                return;
            }

            for (int j = i; j < count - 1; j++)
            {
                books[j] = books[j + 1];
            }

            count--;
            saveBooks();
            printf("Book deleted successfully!\n");
            break;
        }
    }

    if (found == 0)
    {
        printf("Book not found.\n");
    }
}


// --------------------------------------------------
// SORT BOOKS BY TITLE OR ID
// --------------------------------------------------

void sortBooks()
{
    int choice;
    struct Book temp;

    if (count < 2)
    {
        printf("Not enough books to sort.\n");
        return;
    }

    printf("\nSORT BOOKS\n");
    printf("1. Sort by Title\n");
    printf("2. Sort by Book ID\n");
    printf("Enter choice: ");
    scanf("%d", &choice);

    if (choice != 1 && choice != 2)
    {
        printf("Invalid choice!\n");
        return;
    }

    for (int i = 0; i < count - 1; i++)
    {
        for (int j = 0; j < count - i - 1; j++)
        {
            int swap = 0;

            if (choice == 1 && strcmp(books[j].title, books[j + 1].title) > 0)
            {
                swap = 1;
            }
            else if (choice == 2 && books[j].id > books[j + 1].id)
            {
                swap = 1;
            }

            if (swap == 1)
            {
                temp = books[j];
                books[j] = books[j + 1];
                books[j + 1] = temp;
            }
        }
    }

    saveBooks();
    printf("Books sorted successfully!\n");
}


// --------------------------------------------------
// ADMIN DISPLAY BOOKS
// --------------------------------------------------

void adminDisplayBooks()
{
    if (count == 0)
    {
        printf("No books available.\n");
        return;
    }

    for (int i = 0; i < count; i++)
    {
        printf("\n-------------------------\n");
        printf("ID: %d\n", books[i].id);
        printf("Title: %s\n", books[i].title);
        printf("Author: %s\n", books[i].author);

        if (books[i].issued == 1)
        {
            printf("Status: Issued\n");
            printf("Issued By: %s\n", books[i].studentName);
            printf("Student SAP ID: %d\n", books[i].studentSap);
            showDueInfo(books[i].dueDate);
        }
        else
        {
            printf("Status: Available\n");
        }
    }
}


// --------------------------------------------------
// STUDENT DISPLAY BOOKS
// --------------------------------------------------

void studentDisplayBooks(int sap)
{
    if (count == 0)
    {
        printf("No books available.\n");
        return;
    }

    for (int i = 0; i < count; i++)
    {
        printf("\n-------------------------\n");
        printf("ID: %d\n", books[i].id);
        printf("Title: %s\n", books[i].title);
        printf("Author: %s\n", books[i].author);

        if (books[i].issued == 0)
        {
            printf("Status: Available\n");
        }
        else if (books[i].studentSap == sap)
        {
            printf("Status: Issued by YOU\n");
            showDueInfo(books[i].dueDate);
        }
        else
        {
            printf("Status: Issued\n");
        }
    }
}


// --------------------------------------------------
// ADMIN SEARCH BOOK
// --------------------------------------------------

void adminSearchBook()
{
    int ID;
    int found = 0;

    printf("Enter ID to search: ");
    scanf("%d", &ID);

    for (int i = 0; i < count; i++)
    {
        if (books[i].id == ID)
        {
            printf("\nBook Found!\n");
            printf("ID: %d\n", books[i].id);
            printf("Title: %s\n", books[i].title);
            printf("Author: %s\n", books[i].author);

            if (books[i].issued == 1)
            {
                printf("Status: Issued\n");
                printf("Issued By: %s\n", books[i].studentName);
                printf("Student SAP ID: %d\n", books[i].studentSap);
                showDueInfo(books[i].dueDate);
            }
            else
            {
                printf("Status: Available\n");
            }

            found = 1;
            break;
        }
    }

    if (found == 0)
    {
        printf("Book not found.\n");
    }
}


// --------------------------------------------------
// STUDENT SEARCH BOOK
// --------------------------------------------------

void studentSearchBook(int sap)
{
    int ID;
    int found = 0;

    printf("Enter ID to search: ");
    scanf("%d", &ID);

    for (int i = 0; i < count; i++)
    {
        if (books[i].id == ID)
        {
            printf("\nBook Found!\n");
            printf("ID: %d\n", books[i].id);
            printf("Title: %s\n", books[i].title);
            printf("Author: %s\n", books[i].author);

            if (books[i].issued == 0)
            {
                printf("Status: Available\n");
            }
            else if (books[i].studentSap == sap)
            {
                printf("Status: Issued by YOU\n");
                showDueInfo(books[i].dueDate);
            }
            else
            {
                printf("Status: Issued\n");
            }

            found = 1;
            break;
        }
    }

    if (found == 0)
    {
        printf("Book not found.\n");
    }
}


// --------------------------------------------------
// ISSUE BOOK - MAXIMUM 3 BOOKS PER STUDENT
// --------------------------------------------------

void issueBook(int sap, char user[])
{
    int id;
    int found = 0;
    int totalIssued = countIssuedBooks(sap);

    if (totalIssued >= 3)
    {
        printf("\nYou have already issued %d/3 books.\n", totalIssued);
        printf("Maximum book limit reached!\n");
        printf("Return a book before issuing another one.\n");
        return;
    }

    printf("\nYou have issued %d/3 books.\n", totalIssued);
    printf("Enter Book ID to issue: ");
    scanf("%d", &id);

    for (int i = 0; i < count; i++)
    {
        if (books[i].id == id)
        {
            found = 1;

            if (books[i].issued == 1)
            {
                printf("Book is already issued.\n");
            }
            else
            {
                books[i].issued = 1;
                books[i].studentSap = sap;
                strcpy(books[i].studentName, user);
                books[i].dueDate = createDueDate();

                saveBooks();
                totalIssued++;

                printf("\nBook issued successfully!\n");
                showDueDate(books[i].dueDate);
                printf("Loan period: %d days\n", LOAN_DAYS);
                printf("Fine for late return: Rs. %d per day\n", FINE_PER_DAY);
                printf("You have now issued %d/3 books.\n", totalIssued);
            }

            break;
        }
    }

    if (found == 0)
    {
        printf("Book not found.\n");
    }
}


// --------------------------------------------------
// RETURN BOOK AND CALCULATE FINE
// --------------------------------------------------

void returnBook(int sap)
{
    int id;
    int found = 0;

    printf("Enter Book ID to return: ");
    scanf("%d", &id);

    for (int i = 0; i < count; i++)
    {
        if (books[i].id == id)
        {
            found = 1;

            if (books[i].issued == 0)
            {
                printf("Book was not issued.\n");
            }
            else if (books[i].studentSap != sap)
            {
                printf("This book was not issued by you.\n");
            }
            else
            {
                int fine = calculateFine(books[i].dueDate);

                printf("\n========== RETURN SUMMARY ==========\n");
                printf("Book: %s\n", books[i].title);
                showDueDate(books[i].dueDate);

                if (fine > 0)
                {
                    printf("Late return fine: Rs. %d\n", fine);
                    printf("Fine rate: Rs. %d per day\n", FINE_PER_DAY);
                }
                else
                {
                    printf("Returned on time!\n");
                    printf("Fine: Rs. 0\n");
                }

                books[i].issued = 0;
                books[i].studentSap = 0;
                books[i].studentName[0] = '\0';
                books[i].dueDate = 0;

                saveBooks();

                printf("\nBook returned successfully!\n");
                printf("You now have %d/3 books issued.\n", countIssuedBooks(sap));
            }

            break;
        }
    }

    if (found == 0)
    {
        printf("Book not found.\n");
    }
}


// --------------------------------------------------
// MY ISSUED BOOKS
// --------------------------------------------------

void myBooks(int sap)
{
    int total = 0;

    printf("\n========== MY ISSUED BOOKS ==========\n");

    for (int i = 0; i < count; i++)
    {
        if (books[i].issued == 1 && books[i].studentSap == sap)
        {
            printf("\nID: %d\n", books[i].id);
            printf("Title: %s\n", books[i].title);
            printf("Author: %s\n", books[i].author);
            showDueInfo(books[i].dueDate);
            total++;
        }
    }

    if (total == 0)
    {
        printf("\nYou have not issued any books.\n");
    }

    printf("\nBooks Issued: %d/3\n", total);
}


// --------------------------------------------------
// ADMIN MENU
// --------------------------------------------------

void adminMenu()
{
    int choice;

    do
    {
        printf("\n========== ADMIN MENU ==========\n");
        printf("1. Add Book\n");
        printf("2. Display All Books\n");
        printf("3. Search Book\n");
        printf("4. Delete Book\n");
        printf("5. Sort Books\n");
        printf("0. Logout\n");

        printf("Enter choice: ");
        scanf("%d", &choice);

        switch (choice)
        {
            case 1:
                addBook();
                break;
            case 2:
                adminDisplayBooks();
                break;
            case 3:
                adminSearchBook();
                break;
            case 4:
                deleteBook();
                break;
            case 5:
                sortBooks();
                break;
            case 0:
                printf("Admin logged out.\n");
                break;
            default:
                printf("Invalid choice!\n");
        }

    } while (choice != 0);
}


// --------------------------------------------------
// STUDENT MENU
// --------------------------------------------------

void studentMenu(int sap, char user[])
{
    int choice;

    do
    {
        printf("\n========== LIBRARY MENU ==========\n");
        printf("\nHello %s\n", user);
        printf("SAP ID: %d\n", sap);
        printf("Books Issued: %d/3\n\n", countIssuedBooks(sap));

        printf("1. Display Books\n");
        printf("2. Search Book\n");
        printf("3. Issue Book\n");
        printf("4. Return Book\n");
        printf("5. My Issued Books\n");
        printf("6. Sort Books\n");
        printf("0. Exit\n");

        printf("Enter choice: ");
        scanf("%d", &choice);

        switch (choice)
        {
            case 1:
                studentDisplayBooks(sap);
                break;
            case 2:
                studentSearchBook(sap);
                break;
            case 3:
                issueBook(sap, user);
                break;
            case 4:
                returnBook(sap);
                break;
            case 5:
                myBooks(sap);
                break;
            case 6:
                sortBooks();
                break;
            case 0:
                printf("\nGoodbye %s!\n", user);
                break;
            default:
                printf("Invalid choice!\n");
        }

    } while (choice != 0);
}


// --------------------------------------------------
// MAIN FUNCTION
// --------------------------------------------------

int main()
{
    int sap;
    char user[50];

    loadBooks();

    printf("========== LIBRARY LOGIN ==========\n");
    printf("Enter Name: ");
    scanf(" %49[^\n]", user);

    if (strcmp(user, "admin") == 0)
    {
        char password[50];

        printf("Enter Password: ");
        scanf(" %49[^\n]", password);

        if (strcmp(password, "admin123") == 0)
        {
            printf("\nAdmin Login Successful!\n");
            adminMenu();
        }
        else
        {
            printf("\nWrong Admin Password!\n");
        }
    }
    else
    {
        printf("Enter SAP ID: ");

        if (scanf("%d", &sap) != 1 || sap <= 0)
        {
            printf("Invalid SAP ID!\n");
            return 1;
        }

        printf("\nStudent Login Successful!\n");
        studentMenu(sap, user);
    }

    return 0;
}
       
   
