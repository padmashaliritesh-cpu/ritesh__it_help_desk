/* main.c : main menu. Keep the #include lines in this order. */
#include "common.h"
#include "file.h"
#include "user.h"
#include "ticket.h"
#include "tech.h"
#include "assign.h"
#include "priority.h"
#include "trouble.h"
#include "asset.h"
#include "sla.h"
#include "reports.h"

#include <mysql.h>

/* change these to match your MySQL */
#define DB_HOST "localhost"
#define DB_USER "root"
#define DB_PASS "RPG_4128"
#define DB_NAME "helpdesk"

MYSQL *con;
int dbError = 0;

void runQuery(char sql[])
{
    if (mysql_query(con, sql) != 0) {
        printf("MySQL error: %s\n", mysql_error(con));
        dbError = 1;
    }
}
/* makes text safe for SQL, so that words like can't do not break the query */
void safe(char out[], char in[])
{
    mysql_real_escape_string(con, out, in, strlen(in));
}
MYSQL_RES *getRows(char sql[])
{
    MYSQL_RES *result;
    runQuery(sql);
    result = mysql_store_result(con);
    if (result == NULL) {
        printf("Could not read from MySQL. Run helpdesk.mysql first.\n");
        exit(1);
    }
    return result;
}

/* copies the MySQL tables into the arrays when the program starts */
void loadFromMySQL(void)
{
    MYSQL_RES *u, *t, *a;
    MYSQL_ROW row;
    int i;
    u = getRows("SELECT * FROM users ORDER BY user_id");
    t = getRows("SELECT * FROM tickets ORDER BY ticket_id");
    a = getRows("SELECT * FROM assets");

    /* if the database is still empty, keep the records from the .dat files */
    if (mysql_num_rows(u) + mysql_num_rows(t) + mysql_num_rows(a) > 0) {
        for (i = 0; i < MAX && (row = mysql_fetch_row(u)) != NULL; i++) {
            users[i].user_id = atoi(row[0]);
            users[i].employee_id = atoi(row[1]);
            users[i].role = atoi(row[2]);
            strcpy(users[i].name, row[3]);
            strcpy(users[i].department, row[4]);
            strcpy(users[i].email, row[5]);
            strcpy(users[i].mobile, row[6]);
            strcpy(users[i].password, row[7]);
        }
        userCount = i;
        for (i = 0; i < MAX && (row = mysql_fetch_row(t)) != NULL; i++) {
            tickets[i].ticket_id = atoi(row[0]);
            tickets[i].employee_id = atoi(row[1]);
            tickets[i].technician_id = atoi(row[2]);
            strcpy(tickets[i].category, row[3]);
            strcpy(tickets[i].description, row[4]);
            strcpy(tickets[i].priority, row[5]);
            strcpy(tickets[i].status, row[6]);
            strcpy(tickets[i].date, row[7]);
            strcpy(tickets[i].troubleshooting, row[8]);
            strcpy(tickets[i].resolution, row[9]);
            strcpy(tickets[i].comments, row[10]);
            tickets[i].rating = atoi(row[11]);
            tickets[i].escalated = atoi(row[12]);
            tickets[i].created = atol(row[13]);
            tickets[i].assigned = atol(row[14]);
            tickets[i].resolved = atol(row[15]);
        }
        ticketCount = i;
        for (i = 0; i < MAX && (row = mysql_fetch_row(a)) != NULL; i++) {
            assets[i].asset_id = atoi(row[0]);
            assets[i].employee_id = atoi(row[1]);
            strcpy(assets[i].asset_name, row[2]);
            strcpy(assets[i].asset_type, row[3]);
            strcpy(assets[i].serial_no, row[4]);
            strcpy(assets[i].department, row[5]);
            strcpy(assets[i].purchase_date, row[6]);
            strcpy(assets[i].warranty, row[7]);
            strcpy(assets[i].status, row[8]);
        }
        assetCount = i;
    }
    mysql_free_result(u);
    mysql_free_result(t);
    mysql_free_result(a);
}

/* copies the arrays into the MySQL tables */
void saveToMySQL(void)
{
    char sql[2500];
    int i;
    dbError = 0;
    runQuery("START TRANSACTION");

    /* note every status change before the old tickets are removed */
    for (i = 0; i < ticketCount; i++) {
        sprintf(sql, "INSERT INTO ticket_history (ticket_id, old_status, new_status, updated_date) "
                "SELECT ticket_id, status, '%s', NOW() FROM tickets "
                "WHERE ticket_id = %d AND status <> '%s'",
                tickets[i].status, tickets[i].ticket_id, tickets[i].status);
        runQuery(sql);
    }

    runQuery("DELETE FROM users");
    runQuery("DELETE FROM technicians");
    runQuery("DELETE FROM tickets");
    runQuery("DELETE FROM troubleshooting");
    runQuery("DELETE FROM feedback");
    runQuery("DELETE FROM assets");

    for (i = 0; i < userCount; i++) {
        char name[101], dept[61], email[101], mobile[31], pass[41];
        safe(name, users[i].name);
        safe(dept, users[i].department);
        safe(email, users[i].email);
        safe(mobile, users[i].mobile);
        safe(pass, users[i].password);
        sprintf(sql, "INSERT INTO users VALUES (%d, %d, %d, '%s', '%s', '%s', '%s', '%s')",
                users[i].user_id, users[i].employee_id, users[i].role,
                name, dept, email, mobile, pass);
        runQuery(sql);
    }
    for (i = 0; i < ticketCount; i++) {
        char desc[401], diag[301], sol[301], note[161];
        safe(desc, tickets[i].description);
        safe(diag, tickets[i].troubleshooting);
        safe(sol, tickets[i].resolution);
        safe(note, tickets[i].comments);
        sprintf(sql, "INSERT INTO tickets VALUES (%d, %d, %d, '%s', '%s', '%s', '%s', '%s', "
                "'%s', '%s', '%s', %d, %d, %ld, %ld, %ld)",
                tickets[i].ticket_id, tickets[i].employee_id, tickets[i].technician_id,
                tickets[i].category, desc, tickets[i].priority, tickets[i].status,
                tickets[i].date, diag, sol, note, tickets[i].rating, tickets[i].escalated,
                tickets[i].created, tickets[i].assigned, tickets[i].resolved);
        runQuery(sql);
    }
    for (i = 0; i < assetCount; i++) {
        char name[81], type[41], serial[61], dept[61], bought[25], warranty[25], status[41];
        safe(name, assets[i].asset_name);
        safe(type, assets[i].asset_type);
        safe(serial, assets[i].serial_no);
        safe(dept, assets[i].department);
        safe(bought, assets[i].purchase_date);
        safe(warranty, assets[i].warranty);
        safe(status, assets[i].status);
        sprintf(sql, "INSERT INTO assets VALUES (%d, %d, '%s', '%s', '%s', '%s', '%s', '%s', '%s')",
                assets[i].asset_id, assets[i].employee_id, name, type, serial, dept,
                bought, warranty, status);
        runQuery(sql);
    }

    /* these three tables are filled from the tables above */
    runQuery("INSERT INTO technicians (technician_id, name) "
             "SELECT user_id, name FROM users WHERE role = 3");
    runQuery("INSERT INTO troubleshooting (ticket_id, diagnosis, solution) "
             "SELECT ticket_id, troubleshooting, resolution FROM tickets WHERE troubleshooting <> ''");
    runQuery("INSERT INTO feedback (ticket_id, rating, comments) "
             "SELECT ticket_id, rating, comments FROM tickets WHERE rating > 0");

    if (dbError) runQuery("ROLLBACK");
    else runQuery("COMMIT");
}

int main(void)
{
    int choice;
    char dummy[5];
    loadAll();
    con = mysql_init(NULL);
    if (mysql_real_connect(con, DB_HOST, DB_USER, DB_PASS, DB_NAME, 0, NULL, 0) == NULL) {
        printf("MySQL connection failed: %s\n", mysql_error(con));
        return 1;
    }
    loadFromMySQL();
    saveToMySQL();
    do {
        printf("\n========================================\n");
        printf("   IT HELP DESK MANAGEMENT SYSTEM\n");
        printf("========================================\n");
        printf(" 1. Register New User\n 2. View User Details\n 3. Create Support Ticket\n");
        printf(" 4. View All Tickets\n 5. Search Ticket\n 6. Assign Ticket to Technician\n");
        printf(" 7. Update Ticket Priority\n 8. Update Ticket Status\n");
        printf(" 9. Record Troubleshooting Details\n10. Resolve Support Ticket\n");
        printf("11. Close Support Ticket\n12. Manage IT Assets\n13. View Technician Workload\n");
        printf("14. Generate SLA Report\n15. Generate Ticket Reports\n");
        printf("16. View Employee Ticket History\n17. Submit Feedback\n18. Admin Login\n 0. Exit\n");
        choice = readInt("Enter Your Choice");
        switch (choice) {
            case 1: registerUser(); break;
            case 2: viewUsers(); break;
            case 3: createTicket(); break;
            case 4: viewTickets(); break;
            case 5: searchTicket(); break;
            case 6: if (allowed(2)) assignTicket(); break;
            case 7: if (allowed(2)) updatePriority(); break;
            case 8:
            case 9:
            case 10: if (allowed(3)) changeStage(choice); break;
            case 11: if (allowed(4)) changeStage(choice); break;
            case 12: if (allowed(2)) manageAssets(); break;
            case 13: workload(); break;
            case 14: slaReport(); break;
            case 15: reports(); break;
            case 16: employeeHistory(); break;
            case 17: feedback(); break;
            case 18: login(); break;
            case 0: printf("Goodbye.\n"); break;
            default: printf("Invalid choice.\n");
        }
        saveToMySQL();
        if (choice != 0) readText("\nPress Enter to continue", dummy, 5);
    } while (choice != 0);
    mysql_close(con);
    return 0;
}
