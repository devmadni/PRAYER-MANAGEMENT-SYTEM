#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <iomanip>
using namespace std;
class Prayer {
public:
    int id;
    string name; 
    string time; 
    int capacity; 
    int booked; 
    string bookedUsers[10]; 
    Prayer* next;
    Prayer() : id(0), name(""), time(""), capacity(0), booked(0), next(NULL) {}
};

class PrayerSchedule {
public:
    int id;
    string date; 
    Prayer* head;
    PrayerSchedule() : id(0), date(""), head(NULL) {}
};

class User {
public:
    string userId;
    string password;
    User() : userId(""), password("") {}
};

class StackNode {
public:
    string operation; 
    int scheduleId;
    int prayerId;
    Prayer* prayer; 
    StackNode* next;
    StackNode() : scheduleId(0), prayerId(0), prayer(NULL), next(NULL) {}
};

class QueueNode {
public:
    int scheduleId;
    int prayerId;
    string userId;
    QueueNode* next;
    QueueNode() : scheduleId(0), prayerId(0), next(NULL) {}
};

class PrayerManagementApp {
private:
    static const int MAX_SCHEDULES = 20; 
    static const int MAX_USERS = 20; 
    PrayerSchedule* schedules[MAX_SCHEDULES]; 
    User* users[MAX_USERS]; 
    int scheduleCount, userCount, prayerCounter;
    string scheduleFile, userFile;
    StackNode* undoStack;
    QueueNode* completedQueue, *queueTail; 

    void printPadding() {
        cout << "\n\t";
    }

    void saveSchedules() {
        ofstream file(scheduleFile.c_str()); 
        for (int i = 0; i < scheduleCount; i++) {
            file << "S," << schedules[i]->id << "," << schedules[i]->date << "\n";
            Prayer* current = schedules[i]->head;
            while (current != NULL) {
                file << "P," << schedules[i]->id << "," << current->id << ","
                     << current->name << "," << current->time << ","
                     << current->capacity << "," << current->booked;
                for (int j = 0; j < current->booked; j++) {
                    file << "," << current->bookedUsers[j];
                }
                file << "\n";
                current = current->next;
            }
        }
        file.close();
    }

    void loadSchedules() {
        ifstream file(scheduleFile.c_str()); 
        if (!file.is_open()) return; 
        string line;
        while (getline(file, line)) {
            stringstream ss(line);
            string type;
            getline(ss, type, ',');
            if (type == "S") {
                int id;
                string date;
                ss >> id;
                ss.ignore();
                getline(ss, date);
                if (scheduleCount < MAX_SCHEDULES) {
                    schedules[scheduleCount] = new PrayerSchedule();
                    schedules[scheduleCount]->id = id;
                    schedules[scheduleCount]->date = date;
                    scheduleCount++;
                    if (id >= scheduleCount) scheduleCount = id + 1;
                }
            } else if (type == "P") {
                int scheduleId, prayerId, capacity, booked;
                string name, time;
                ss >> scheduleId;
                ss.ignore();
                ss >> prayerId;
                ss.ignore();
                getline(ss, name, ',');
                getline(ss, time, ',');
                ss >> capacity;
                ss.ignore();
                ss >> booked;
                Prayer* prayer = new Prayer();
                prayer->id = prayerId;
                prayer->name = name;
                prayer->time = time;
                prayer->capacity = capacity;
                prayer->booked = booked;
                for (int i = 0; i < booked; i++) {
                    ss.ignore();
                    getline(ss, prayer->bookedUsers[i], ',');
                }
                for (int i = 0; i < scheduleCount; i++) {
                    if (schedules[i]->id == scheduleId) {
                        Prayer* current = schedules[i]->head;
                        if (current == NULL) {
                            schedules[i]->head = prayer;
                        } else {
                            while (current->next != NULL) current = current->next;
                            current->next = prayer;
                        }
                        break;
                    }
                }
                if (prayerId >= prayerCounter) prayerCounter = prayerId + 1;
            }
        }
        file.close();
    }

    void saveUsers() {
        ofstream file(userFile.c_str()); // Use c_str()
        for (int i = 0; i < userCount; i++) {
            file << users[i]->userId << "," << users[i]->password << "\n";
        }
        file.close();
    }

    void loadUsers() {
        ifstream file(userFile.c_str()); 
        if (!file.is_open()) return; 
        string line;
        while (getline(file, line)) {
            stringstream ss(line);
            string userId, password;
            getline(ss, userId, ',');
            getline(ss, password);
            if (userCount < MAX_USERS) {
                users[userCount] = new User();
                users[userCount]->userId = userId;
                users[userCount]->password = password;
                userCount++;
            }
        }
        file.close();
    }

    void pushUndo(string op, int scheduleId, int prayerId, Prayer* prayer = NULL) {
        StackNode* node = new StackNode();
        node->operation = op;
        node->scheduleId = scheduleId;
        node->prayerId = prayerId;
        if (prayer != NULL) {
            node->prayer = new Prayer();
            node->prayer->id = prayer->id;
            node->prayer->name = prayer->name;
            node->prayer->time = prayer->time;
            node->prayer->capacity = prayer->capacity;
            node->prayer->booked = prayer->booked;
            for (int i = 0; i < prayer->booked; i++) {
                node->prayer->bookedUsers[i] = prayer->bookedUsers[i];
            }
        }
        node->next = undoStack;
        undoStack = node;
    }

    void enqueueCompleted(int scheduleId, int prayerId, string userId) {
        QueueNode* node = new QueueNode();
        node->scheduleId = scheduleId;
        node->prayerId = prayerId;
        node->userId = userId;
        node->next = NULL;
        if (completedQueue == NULL) {
            completedQueue = queueTail = node;
        } else {
            queueTail->next = node;
            queueTail = node;
        }
    }

    bool authenticateUser(string& userId) {
        printPadding();
        cout << "User ID: ";
        cin >> userId;
        printPadding();
        cout << "Password: ";
        string password;
        cin >> password;
        for (int i = 0; i < userCount; i++) {
            if (users[i]->userId == userId && users[i]->password == password) {
                return true;
            }
        }
        return false;
    }

public:
    PrayerManagementApp() : scheduleCount(0), userCount(0), prayerCounter(1),
                           scheduleFile("schedules.txt"), userFile("users.txt"),
                           undoStack(NULL), completedQueue(NULL), queueTail(NULL) {
        for (int i = 0; i < MAX_SCHEDULES; i++) schedules[i] = NULL;
        for (int i = 0; i < MAX_USERS; i++) users[i] = NULL;
        loadSchedules();
        loadUsers();
    }

    ~PrayerManagementApp() {
        for (int i = 0; i < scheduleCount; i++) {
            Prayer* current = schedules[i]->head;
            while (current != NULL) {
                Prayer* temp = current;
                current = current->next;
                delete temp;
            }
            delete schedules[i];
        }
        for (int i = 0; i < userCount; i++) delete users[i];
        while (undoStack != NULL) {
            StackNode* temp = undoStack;
            undoStack = undoStack->next;
            if (temp->prayer != NULL) delete temp->prayer;
            delete temp;
        }
        while (completedQueue != NULL) {
            QueueNode* temp = completedQueue;
            completedQueue = completedQueue->next;
            delete temp;
        }
    }
void showMainMenu() {
    printPadding();
    cout << setw(35) << "=== Prayer Management System ===" << endl;
    printPadding();
    cout << "Description: A Data Structures and Algorithms (DSA) Final Project" << endl;
    cout << "This system manages prayer schedules and user accounts efficiently" << endl;
    cout << "using advanced data structures for optimal performance." << endl;
    printPadding();
        cout << left << setw(20) << "1. Admin Login" << ": Access administrative features" << endl;
    printPadding();
    cout << left << setw(20) << "2. User Login" << ": Log in to an existing user account" << endl;
    printPadding();
    cout << left << setw(20) << "3. User Sign Up" << ": Create a new user account" << endl;
    printPadding();
    cout << left << setw(20) << "0. Exit" << ": Exit the application" << endl;
    printPadding();
        cout << "Developed by: Madni Sagheer & Mansoor Shehzad" << endl;
    cout << "DSA Final Project" << endl;
    printPadding();
        cout << "Enter your choice (0-3): ";
}

void showAdminMenu() {
    printPadding();
    cout << setw(35) << "=== Admin Menu ===" << endl;
    printPadding();
    cout << "Description: Administrative controls for Prayer Management System" << endl;
    cout << "Manage prayer schedules and system operations efficiently." << endl;
    printPadding();
    
    cout << left << setw(20) << "1. Add Schedule" << ": Create a new prayer schedule" << endl;
    printPadding();
    cout << left << setw(20) << "2. Add Prayer" << ": Add a prayer to an existing schedule" << endl;
    printPadding();
    cout << left << setw(20) << "3. Delete Prayer" << ": Remove a prayer from a schedule" << endl;
    printPadding();
    cout << left << setw(20) << "4. Delete Schedule" << ": Delete an entire prayer schedule" << endl;
    printPadding();
    cout << left << setw(20) << "5. View Schedules" << ": Display all prayer schedules" << endl;
    printPadding();
    cout << left << setw(20) << "6. View Completed" << ": Show completed prayer sessions" << endl;
    printPadding();
    cout << left << setw(20) << "7. Undo" << ": Revert the last administrative action" << endl;
    printPadding();
    cout << left << setw(20) << "0. Back" << ": Return to the main menu" << endl;
    printPadding();
        cout << "Developed by: Madni Sagheer & Mansoor Shehzad" << endl;
    cout << "DSA Final Project" << endl;
    printPadding();
        cout << "Enter your choice (0-7): ";
}

    void showUserMenu() {
    printPadding();
    cout << setw(35) << "=== User Menu ===" << endl;
    printPadding();
    cout << "Description: User controls for Prayer Management System" << endl;
    cout << "Book and manage your prayer slots with ease." << endl;
    printPadding();
        cout << left << setw(20) << "1. Book Prayer" << ": Reserve a prayer slot" << endl;
    printPadding();
    cout << left << setw(20) << "2. Cancel Booking" << ": Cancel a reserved prayer slot" << endl;
    printPadding();
    cout << left << setw(20) << "3. View Booked Slots" << ": Display your booked prayer slots" << endl;
    printPadding();
    cout << left << setw(20) << "4. View Available Slots" << ": Show available prayer slots" << endl;
    printPadding();
    cout << left << setw(20) << "0. Back" << ": Return to the main menu" << endl;
    printPadding();
        cout << "Developed by: Madni Sagheer & Mansoor Shehzad" << endl;
    cout << "DSA Final Project" << endl;
    printPadding();
        cout << "Enter your choice (0-4): ";
}

    void addSchedule() {
        if (scheduleCount >= MAX_SCHEDULES) {
            printPadding();
            cout << "Max schedules reached\n";
            return;
        }
        printPadding();
        cout << "Date (e.g., 2025-06-01): ";
        string date;
        cin >> date;
        PrayerSchedule* schedule = new PrayerSchedule();
        schedule->id = scheduleCount + 1;
        schedule->date = date;
        schedules[scheduleCount++] = schedule;
        saveSchedules();
        pushUndo("create_schedule", schedule->id, 0);
        printPadding();
        cout << "Schedule added\n";
    }

    void addPrayer() {
        if (scheduleCount == 0) {
            printPadding();
            cout << "No schedules\n";
            return;
        }
        showSchedules();
        printPadding();
        cout << "Schedule ID: ";
        int id;
        cin >> id;
        PrayerSchedule* schedule = NULL;
        for (int i = 0; i < scheduleCount; i++) {
            if (schedules[i]->id == id) {
                schedule = schedules[i];
                break;
            }
        }
        if (schedule == NULL) {
            printPadding();
            cout << "Invalid ID\n";
            return;
        }
        printPadding();
        cout << "Prayer name (e.g., Fajr): ";
        string name;
        cin >> name;
        printPadding();
        cout << "Time (e.g., 05:30): ";
        string time;
        cin >> time;
        printPadding();
        cout << "Capacity (max 10): ";
        int capacity;
        cin >> capacity;
        if (capacity > 10) capacity = 10;
        Prayer* prayer = new Prayer();
        prayer->id = prayerCounter++;
        prayer->name = name;
        prayer->time = time;
        prayer->capacity = capacity;
        Prayer* current = schedule->head;
        if (current == NULL) {
            schedule->head = prayer;
        } else {
            while (current->next != NULL) current = current->next;
            current->next = prayer;
        }
        saveSchedules();
        pushUndo("add_prayer", id, prayer->id, prayer);
        printPadding();
        cout << "Prayer added\n";
    }

    void deletePrayer() {
        if (scheduleCount == 0) {
            printPadding();
            cout << "No schedules\n";
            return;
        }
        showSchedules();
        printPadding();
        cout << "Schedule ID: ";
        int id;
        cin >> id;
        PrayerSchedule* schedule = NULL;
        for (int i = 0; i < scheduleCount; i++) {
            if (schedules[i]->id == id) {
                schedule = schedules[i];
                break;
            }
        }
        if (schedule == NULL) {
            printPadding();
            cout << "Invalid ID\n";
            return;
        }
        showPrayers(id);
        printPadding();
        cout << "Prayer ID: ";
        int prayerId;
        cin >> prayerId;
        Prayer* current = schedule->head;
        Prayer* prev = NULL;
        while (current != NULL) {
            if (current->id == prayerId) {
                for (int i = 0; i < current->booked; i++) {
                    enqueueCompleted(id, prayerId, current->bookedUsers[i]);
                }
                Prayer* copy = new Prayer(*current);
                if (prev == NULL) {
                    schedule->head = current->next;
                } else {
                    prev->next = current->next;
                }
                pushUndo("delete_prayer", id, prayerId, copy);
                delete current;
                saveSchedules();
                printPadding();
                cout << "Prayer deleted\n";
                return;
            }
            prev = current;
            current = current->next;
        }
        printPadding();
        cout << "Prayer not found\n";
    }

    void deleteSchedule() {
        if (scheduleCount == 0) {
            printPadding();
            cout << "No schedules\n";
            return;
        }
        showSchedules();
        printPadding();
        cout << "Schedule ID: ";
        int id;
        cin >> id;
        for (int i = 0; i < scheduleCount; i++) {
            if (schedules[i]->id == id) {
                Prayer* current = schedules[i]->head;
                while (current != NULL) {
                    for (int j = 0; j < current->booked; j++) {
                        enqueueCompleted(id, current->id, current->bookedUsers[j]);
                    }
                    current = current->next;
                }
                pushUndo("delete_schedule", id, 0);
                delete schedules[i];
                for (int j = i; j < scheduleCount - 1; j++) {
                    schedules[j] = schedules[j + 1];
                }
                schedules[--scheduleCount] = NULL;
                saveSchedules();
                printPadding();
                cout << "Schedule deleted\n";
                return;
            }
        }
        printPadding();
        cout << "Invalid ID\n";
    }

    void showSchedules() {
        printPadding();
        if (scheduleCount == 0) {
            cout << "No schedules\n";
            return;
        }
        cout << "Schedules:\n";
        for (int i = 0; i < scheduleCount; i++) {
            printPadding();
            cout << schedules[i]->id << ". " << schedules[i]->date;
        }
    }

    void showPrayers(int scheduleId) {
        PrayerSchedule* schedule = NULL;
        for (int i = 0; i < scheduleCount; i++) {
            if (schedules[i]->id == scheduleId) {
                schedule = schedules[i];
                break;
            }
        }
        if (schedule == NULL) {
            printPadding();
            cout << "Invalid ID\n";
            return;
        }
        printPadding();
        cout << "Prayers for " << schedule->date << ":\n";
        Prayer* current = schedule->head;
        if (current == NULL) {
            printPadding();
            cout << "No prayers\n";
            return;
        }
        while (current != NULL) {
            printPadding();
            cout << current->id << ". " << current->name << " at "
                 << current->time << " (" << current->booked << "/" << current->capacity << ")";
            current = current->next;
        }
    }

    void showCompleted() {
        printPadding();
        if (completedQueue == NULL) {
            cout << "No completed prayers\n";
            return;
        }
        cout << "Completed Prayers:\n";
        QueueNode* current = completedQueue;
        while (current != NULL) {
            printPadding();
            cout << "Schedule " << current->scheduleId << ", Prayer "
                 << current->prayerId << " by " << current->userId;
            current = current->next;
        }
    }

    void undo() {
        if (undoStack == NULL) {
            printPadding();
            cout << "Nothing to undo\n";
            return;
        }
        StackNode* node = undoStack;
        undoStack = undoStack->next;
        if (node->operation == "create_schedule") {
            for (int i = 0; i < scheduleCount; i++) {
                if (schedules[i]->id == node->scheduleId) {
                    delete schedules[i];
                    for (int j = i; j < scheduleCount - 1; j++) {
                        schedules[j] = schedules[j + 1];
                    }
                    schedules[--scheduleCount] = NULL;
                    break;
                }
            }
        } else if (node->operation == "add_prayer") {
            for (int i = 0; i < scheduleCount; i++) {
                if (schedules[i]->id == node->scheduleId) {
                    Prayer* current = schedules[i]->head;
                    Prayer* prev = NULL;
                    while (current != NULL) {
                        if (current->id == node->prayerId) {
                            if (prev == NULL) {
                                schedules[i]->head = current->next;
                            } else {
                                prev->next = current->next;
                            }
                            delete current;
                            break;
                        }
                        prev = current;
                        current = current->next;
                    }
                    break;
                }
            }
        } else if (node->operation == "delete_prayer") {
            for (int i = 0; i < scheduleCount; i++) {
                if (schedules[i]->id == node->scheduleId) {
                    Prayer* newPrayer = new Prayer(*node->prayer);
                    Prayer* current = schedules[i]->head;
                    if (current == NULL) {
                        schedules[i]->head = newPrayer;
                    } else {
                        while (current->next != NULL) current = current->next;
                        current->next = newPrayer;
                    }
                    break;
                }
            }
        }
        saveSchedules();
        printPadding();
        cout << "Undid action\n";
        if (node->prayer != NULL) delete node->prayer;
        delete node;
    }

    void signUp() {
        if (userCount >= MAX_USERS) {
            printPadding();
            cout << "Max users reached\n";
            return;
        }
        printPadding();
        cout << "User ID: ";
        string userId;
        cin >> userId;
        for (int i = 0; i < userCount; i++) {
            if (users[i]->userId == userId) {
                printPadding();
                cout << "ID exists\n";
                return;
            }
        }
        printPadding();
        cout << "Password: ";
        string password;
        cin >> password;
        users[userCount] = new User();
        users[userCount]->userId = userId;
        users[userCount]->password = password;
        userCount++;
        saveUsers();
        printPadding();
        cout << "Signed up\n";
    }

    void bookPrayer(string userId) {
        if (scheduleCount == 0) {
            printPadding();
            cout << "No schedules\n";
            return;
        }
        showSchedules();
        printPadding();
        cout << "Schedule ID: ";
        int id;
        cin >> id;
        PrayerSchedule* schedule = NULL;
        for (int i = 0; i < scheduleCount; i++) {
            if (schedules[i]->id == id) {
                schedule = schedules[i];
                break;
            }
        }
        if (schedule == NULL) {
            printPadding();
            cout << "Invalid ID\n";
            return;
        }
        showPrayers(id);
        printPadding();
        cout << "Prayer ID: ";
        int prayerId;
        cin >> prayerId;
        Prayer* current = schedule->head;
        while (current != NULL) {
            if (current->id == prayerId) {
                if (current->booked >= current->capacity) {
                    printPadding();
                    cout << "No slots available\n";
                    return;
                }
                for (int i = 0; i < current->booked; i++) {
                    if (current->bookedUsers[i] == userId) {
                        printPadding();
                        cout << "Already booked\n";
                        return;
                    }
                }
                current->bookedUsers[current->booked++] = userId;
                saveSchedules();
                printPadding();
                cout << "Booked\n";
                return;
            }
            current = current->next;
        }
        printPadding();
        cout << "Prayer not found\n";
    }

    void cancelBooking(string userId) {
        if (scheduleCount == 0) {
            printPadding();
            cout << "No schedules\n";
            return;
        }
        showSchedules();
        printPadding();
        cout << "Schedule ID: ";
        int id;
        cin >> id;
        PrayerSchedule* schedule = NULL;
        for (int i = 0; i < scheduleCount; i++) {
            if (schedules[i]->id == id) {
                schedule = schedules[i];
                break;
            }
        }
        if (schedule == NULL) {
            printPadding();
            cout << "Invalid ID\n";
            return;
        }
        showPrayers(id);
        printPadding();
        cout << "Prayer ID: ";
        int prayerId;
        cin >> prayerId;
        Prayer* current = schedule->head;
        while (current != NULL) {
            if (current->id == prayerId) {
                for (int i = 0; i < current->booked; i++) {
                    if (current->bookedUsers[i] == userId) {
                        for (int j = i; j < current->booked - 1; j++) {
                            current->bookedUsers[j] = current->bookedUsers[j + 1];
                        }
                        current->booked--;
                        enqueueCompleted(id, prayerId, userId);
                        saveSchedules();
                        printPadding();
                        cout << "Booking cancelled\n";
                        return;
                    }
                }
                printPadding();
                cout << "Not booked\n";
                return;
            }
            current = current->next;
        }
        printPadding();
        cout << "Prayer not found\n";
    }

    void showBookedSlots(string userId) {
        printPadding();
        bool found = false;
        cout << "Your Bookings:\n";
        for (int i = 0; i < scheduleCount; i++) {
            Prayer* current = schedules[i]->head;
            while (current != NULL) {
                for (int j = 0; j < current->booked; j++) {
                    if (current->bookedUsers[j] == userId) {
                        printPadding();
                        cout << schedules[i]->date << ": " << current->name
                             << " at " << current->time;
                        found = true;
                    }
                }
                current = current->next;
            }
        }
        if (!found) {
            printPadding();
            cout << "No bookings\n";
        }
    }

    void showAvailableSlots() {
        printPadding();
        if (scheduleCount == 0) {
            cout << "No schedules\n";
            return;
        }
        cout << "Available Slots:\n";
        for (int i = 0; i < scheduleCount; i++) {
            printPadding();
            cout << schedules[i]->id << ". " << schedules[i]->date;
            Prayer* current = schedules[i]->head;
            if (current == NULL) {
                printPadding();
                cout << "No prayers";
            }
            while (current != NULL) {
                printPadding();
                cout << current->id << ". " << current->name << " at "
                     << current->time << " (" << (current->capacity - current->booked) << " free)";
                current = current->next;
            }
        }
    }

    void run() {
        int choice;
        do {
            showMainMenu();
            cin >> choice;
            if (choice == 1) { 
                int adminChoice;
                do {
                    showAdminMenu();
                    cin >> adminChoice;
                    switch (adminChoice) {
                        case 1: addSchedule(); break;
                        case 2: addPrayer(); break;
                        case 3: deletePrayer(); break;
                        case 4: deleteSchedule(); break;
                        case 5: showSchedules(); break;
                        case 6: showCompleted(); break;
                        case 7: undo(); break;
                        case 0: break;
                        default: printPadding(); cout << "Invalid choice\n";
                    }
                    if (adminChoice != 0) {
                        printPadding();
                        cout << "Press Enter...";
                        cin.ignore();
                        cin.get();
                    }
                } while (adminChoice != 0);
            } else if (choice == 2) { 
                string userId;
                if (authenticateUser(userId)) {
                    int userChoice;
                    do {
                        showUserMenu();
                        cin >> userChoice;
                        switch (userChoice) {
                            case 1: bookPrayer(userId); break;
                            case 2: cancelBooking(userId); break;
                            case 3: showBookedSlots(userId); break;
                            case 4: showAvailableSlots(); break;
                            case 0: break;
                            default: printPadding(); cout << "Invalid choice\n";
                        }
                        if (userChoice != 0) {
                            printPadding();
                            cout << "Press Enter...";
                            cin.ignore();
                            cin.get();
                        }
                    } while (userChoice != 0);
                } else {
                    printPadding();
                    cout << "Login failed\n";
                    printPadding();
                    cout << "Press Enter...";
                    cin.ignore();
                    cin.get();
                }
            } else if (choice == 3) { // Sign Up
                signUp();
                printPadding();
                cout << "Press Enter...";
                cin.ignore();
                cin.get();
            } else if (choice != 0) {
                printPadding();
                cout << "Invalid choice\n";
                printPadding();
                cout << "Press Enter...";
                cin.ignore();
                cin.get();
            }
        } while (choice != 0);
    }
};

int main() {
    PrayerManagementApp app;
    app.run();
    return 0;
}
