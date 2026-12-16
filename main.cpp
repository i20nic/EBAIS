#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <limits>
#include <algorithm>

using namespace std;

// EBAIS - External Business Affairs Inventory System
// C++11 single-file starter. Data files are created automatically.
// Demo note: passwords are stored as plain text to remain compatible with
// a beginner text-file project. Do not use this authentication design in production.

const string RECORDS_FILE = "records.txt";
const string PENDING_FILE = "pending.txt";
const string INVENTORY_FILE = "Inventory.txt";

struct Account {
    string email, password, username, role;
    int category;
    string status;       // active or banned
    double balance;
};

struct Item {
    int id;
    string name;
    int quantity;
    double price;
    bool available;
};

struct CartItem {
    int itemId;
    string name;
    int quantity;
    double price;
};

void pauseScreen() {
    cout << "\nPress Enter to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

void clearScreen() {
    // Use a portable blank-line approach instead of depending on Windows CLS.
    cout << string(3, '\n');
}

int readInt(const string& prompt, int minValue, int maxValue) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value && value >= minValue && value <= maxValue) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        cout << "Invalid input. Please enter a number from "
             << minValue << " to " << maxValue << ".\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

double readMoney(const string& prompt, double minValue) {
    double value;
    while (true) {
        cout << prompt;
        if (cin >> value && value >= minValue) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        cout << "Invalid amount. Please try again.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

string readNonEmpty(const string& prompt) {
    string value;
    do {
        cout << prompt;
        getline(cin, value);
        if (value.empty()) cout << "This field cannot be empty.\n";
    } while (value.empty());
    return value;
}

vector<string> split(const string& line, char delimiter) {
    vector<string> fields;
    string field;
    stringstream stream(line);
    while (getline(stream, field, delimiter)) fields.push_back(field);
    return fields;
}

bool accountExists(const string& email, const string& username) {
    const string files[] = { RECORDS_FILE, PENDING_FILE };
    for (int i = 0; i < 2; ++i) {
        ifstream file(files[i].c_str());
        string line;
        while (getline(file, line)) {
            vector<string> f = split(line, '|');
            if (f.size() >= 3 && (f[0] == email || f[2] == username))
                return true;
        }
    }
    return false;
}

vector<Account> loadAccounts(const string& filename) {
    vector<Account> accounts;
    ifstream file(filename.c_str());
    string line;
    while (getline(file, line)) {
        vector<string> f = split(line, '|');
        if (f.size() < 7) continue;
        Account a;
        try {
            a.email = f[0];
            a.password = f[1];
            a.username = f[2];
            a.role = f[3];
            a.category = stoi(f[4]);
            a.status = f[5];
            a.balance = stod(f[6]);
            accounts.push_back(a);
        } catch (...) {
            // Skip malformed records instead of crashing.
        }
    }
    return accounts;
}

bool saveAccounts(const vector<Account>& accounts, const string& filename) {
    ofstream file(filename.c_str());
    if (!file) return false;
    for (size_t i = 0; i < accounts.size(); ++i) {
        file << accounts[i].email << '|'
             << accounts[i].password << '|'
             << accounts[i].username << '|'
             << accounts[i].role << '|'
             << accounts[i].category << '|'
             << accounts[i].status << '|'
             << fixed << setprecision(2) << accounts[i].balance << '\n';
    }
    return true;
}

vector<Item> loadInventory() {
    vector<Item> items;
    ifstream file(INVENTORY_FILE.c_str());
    string line;
    while (getline(file, line)) {
        vector<string> f = split(line, '|');
        if (f.size() < 5) continue;
        try {
            Item item;
            item.id = stoi(f[0]);
            item.name = f[1];
            item.quantity = stoi(f[2]);
            item.price = stod(f[3]);
            item.available = (f[4] == "1");
            items.push_back(item);
        } catch (...) {
            // Ignore malformed inventory lines.
        }
    }
    return items;
}

bool saveInventory(const vector<Item>& items) {
    ofstream file(INVENTORY_FILE.c_str());
    if (!file) return false;
    for (size_t i = 0; i < items.size(); ++i) {
        file << items[i].id << '|'
             << items[i].name << '|'
             << items[i].quantity << '|'
             << fixed << setprecision(2) << items[i].price << '|'
             << (items[i].available ? 1 : 0) << '\n';
    }
    return true;
}

int findItemIndex(const vector<Item>& items, int id) {
    for (size_t i = 0; i < items.size(); ++i)
        if (items[i].id == id) return static_cast<int>(i);
    return -1;
}

void showInventory(const vector<Item>& items) {
    cout << "\n==================== INVENTORY ====================\n";
    cout << left << setw(8) << "ID" << setw(30) << "ITEM"
         << right << setw(10) << "STOCK" << setw(12) << "PRICE"
         << setw(14) << "STATUS" << '\n';
    cout << string(74, '-') << '\n';
    if (items.empty()) {
        cout << "No inventory items found. Super Admin can add items.\n";
        return;
    }
    for (size_t i = 0; i < items.size(); ++i) {
        cout << left << setw(8) << items[i].id
             << setw(30) << items[i].name
             << right << setw(10) << items[i].quantity
             << setw(12) << fixed << setprecision(2) << items[i].price
             << setw(14) << (items[i].available ? "Available" : "Unavailable")
             << '\n';
    }
}

void addInventoryItem() {
    vector<Item> items = loadInventory();
    Item item;
    item.id = readInt("New item ID: ", 1, 999999);
    if (findItemIndex(items, item.id) != -1) {
        cout << "That ID already exists.\n";
        return;
    }
    item.name = readNonEmpty("Item name: ");
    item.quantity = readInt("Initial quantity: ", 0, 1000000);
    item.price = readMoney("Price: ", 0.0);
    item.available = true;
    items.push_back(item);
    cout << (saveInventory(items) ? "Item added and saved.\n" : "Could not save inventory.\n");
}

void updateInventoryItem(bool availabilityOnly) {
    vector<Item> items = loadInventory();
    showInventory(items);
    int id = readInt("\nEnter item ID to update: ", 1, 999999);
    int index = findItemIndex(items, id);
    if (index == -1) {
        cout << "Item not found.\n";
        return;
    }
    Item& item = items[index];
    if (availabilityOnly) {
        cout << "1. Available\n2. Unavailable\n";
        item.available = (readInt("Choose status: ", 1, 2) == 1);
    } else {
        cout << "1. Change name\n2. Change quantity\n3. Change price\n4. Change availability\n";
        int choice = readInt("Choose field: ", 1, 4);
        if (choice == 1) item.name = readNonEmpty("New name: ");
        else if (choice == 2) item.quantity = readInt("New quantity: ", 0, 1000000);
        else if (choice == 3) item.price = readMoney("New price: ", 0.0);
        else item.available = (readInt("1 Available / 2 Unavailable: ", 1, 2) == 1);
    }
    cout << (saveInventory(items) ? "Inventory updated and saved.\n" : "Could not save inventory.\n");
}

void deleteInventoryItem() {
    vector<Item> items = loadInventory();
    showInventory(items);
    int id = readInt("\nEnter item ID to delete: ", 1, 999999);
    int index = findItemIndex(items, id);
    if (index == -1) {
        cout << "Item not found.\n";
        return;
    }
    string confirm = readNonEmpty("Delete this item? (y/n): ");
    if (confirm == "y" || confirm == "Y") {
        items.erase(items.begin() + index);
        cout << (saveInventory(items) ? "Item deleted.\n" : "Could not save inventory.\n");
    } else {
        cout << "Deletion cancelled.\n";
    }
}

void superAdminInventoryMenu() {
    int choice;
    do {
        cout << "\n========== SUPER ADMIN: INVENTORY ==========\n"
             << "1. Add item\n2. Update item\n3. Delete item\n4. View inventory\n5. Back\n";
        choice = readInt("Choose: ", 1, 5);
        if (choice == 1) addInventoryItem();
        else if (choice == 2) updateInventoryItem(false);
        else if (choice == 3) deleteInventoryItem();
        else if (choice == 4) showInventory(loadInventory());
    } while (choice != 5);
}

void adminInventoryMenu() {
    int choice;
    do {
        cout << "\n========== ADMIN: INVENTORY ==========\n"
             << "1. Set item availability\n2. Update stock quantity\n3. View inventory\n4. Back\n";
        choice = readInt("Choose: ", 1, 4);
        if (choice == 1) updateInventoryItem(true);
        else if (choice == 2) {
            vector<Item> items = loadInventory();
            showInventory(items);
            int id = readInt("Item ID: ", 1, 999999);
            int index = findItemIndex(items, id);
            if (index == -1) cout << "Item not found.\n";
            else {
                items[index].quantity = readInt("New stock quantity: ", 0, 1000000);
                cout << (saveInventory(items) ? "Stock updated.\n" : "Could not save inventory.\n");
            }
        } else if (choice == 3) showInventory(loadInventory());
    } while (choice != 4);
}

void approvePendingAccounts() {
    vector<Account> pending = loadAccounts(PENDING_FILE);
    if (pending.empty()) {
        cout << "There are no pending registrations.\n";
        return;
    }
    cout << "\n========== PENDING REGISTRATIONS ==========\n";
    for (size_t i = 0; i < pending.size(); ++i) {
        cout << i + 1 << ". " << pending[i].email << " | "
             << pending[i].username << " | category " << pending[i].category << '\n';
    }
    int selected = readInt("Select account number (0 to cancel): ", 0,
                           static_cast<int>(pending.size()));
    if (selected == 0) return;

    Account chosen = pending[selected - 1];
    cout << "1. Approve\n2. Reject\n";
    int action = readInt("Choose: ", 1, 2);
    pending.erase(pending.begin() + (selected - 1));
    if (action == 1) {
        vector<Account> records = loadAccounts(RECORDS_FILE);
        chosen.status = "active";
        records.push_back(chosen);
        if (!saveAccounts(records, RECORDS_FILE)) {
            cout << "Could not save approved account. Pending list was not changed.\n";
            return;
        }
        cout << "Account approved.\n";
    } else {
        cout << "Registration rejected.\n";
    }
    saveAccounts(pending, PENDING_FILE);
}

void createAdminAccount() {
    Account a;
    a.username = readNonEmpty("Admin username: ");
    a.email = readNonEmpty("Admin email: ");
    if (accountExists(a.email, a.username)) {
        cout << "Email or username already exists.\n";
        return;
    }
    a.password = readNonEmpty("Admin password: ");
    a.role = "admin";
    a.category = 555;
    a.status = "active";
    a.balance = 0.0;
    vector<Account> records = loadAccounts(RECORDS_FILE);
    records.push_back(a);
    cout << (saveAccounts(records, RECORDS_FILE) ? "Admin account created.\n" : "Could not save account.\n");
}

void banAccount() {
    vector<Account> records = loadAccounts(RECORDS_FILE);
    if (records.empty()) {
        cout << "No registered accounts found.\n";
        return;
    }
    for (size_t i = 0; i < records.size(); ++i)
        cout << records[i].email << " | " << records[i].username
             << " | " << records[i].role << " | " << records[i].status << '\n';

    string email = readNonEmpty("Enter exact email to ban/unban: ");
    for (size_t i = 0; i < records.size(); ++i) {
        if (records[i].email == email) {
            if (records[i].role == "superadmin") {
                cout << "Super Admin accounts cannot be banned here.\n";
                return;
            }
            cout << "1. Ban\n2. Reactivate\n";
            int action = readInt("Choose: ", 1, 2);
            records[i].status = (action == 1 ? "banned" : "active");
            cout << (saveAccounts(records, RECORDS_FILE) ? "Account status updated.\n" : "Could not save records.\n");
            return;
        }
    }
    cout << "Email not found.\n";
}

void superAdminMenu() {
    int choice;
    do {
        cout << "\n============================================\n"
             << "              SUPER ADMIN MENU\n"
             << "============================================\n"
             << "1. Manage inventory\n2. Approve/reject registrations\n"
             << "3. Create admin account\n4. Ban/reactivate account\n5. Logout\n";
        choice = readInt("Choose: ", 1, 5);
        if (choice == 1) superAdminInventoryMenu();
        else if (choice == 2) approvePendingAccounts();
        else if (choice == 3) createAdminAccount();
        else if (choice == 4) banAccount();
    } while (choice != 5);
}

void adminMenu() {
    int choice;
    do {
        cout << "\n============================================\n"
             << "                  ADMIN MENU\n"
             << "============================================\n"
             << "1. Manage inventory availability and stock\n"
             << "2. View products/inventory\n3. View services\n4. Logout\n";
        choice = readInt("Choose: ", 1, 4);
        if (choice == 1) adminInventoryMenu();
        else if (choice == 2) showInventory(loadInventory());
        else if (choice == 3) {
            cout << "\nCampus services:\n"
                 << "- Printing\n- ID services\n- Laminating\n- Ring binding\n"
                 << "- Vehicle stickers\n";
        }
    } while (choice != 4);
}

void showServices() {
    cout << "\n================ CAMPUS SERVICES ================\n"
         << "1. Printing\n2. ID services\n3. Laminating\n"
         << "4. Ring binding\n5. Vehicle stickers\n";
    cout << "Please coordinate with the External Business Affairs office for service details.\n";
}

void viewCart(const vector<CartItem>& cart) {
    if (cart.empty()) {
        cout << "Your cart is empty.\n";
        return;
    }
    double total = 0.0;
    cout << "\n================ YOUR CART ================\n";
    for (size_t i = 0; i < cart.size(); ++i) {
        double subtotal = cart[i].price * cart[i].quantity;
        total += subtotal;
        cout << cart[i].name << " x " << cart[i].quantity
             << " @ " << fixed << setprecision(2) << cart[i].price
             << " = " << subtotal << '\n';
    }
    cout << "TOTAL: " << fixed << setprecision(2) << total << '\n';
}

void addToCart(vector<CartItem>& cart) {
    vector<Item> items = loadInventory();
    showInventory(items);
    int id = readInt("Enter item ID to add: ", 1, 999999);
    int index = findItemIndex(items, id);
    if (index == -1 || !items[index].available || items[index].quantity <= 0) {
        cout << "Item is unavailable or not found.\n";
        return;
    }
    int quantity = readInt("Quantity: ", 1, items[index].quantity);
    for (size_t i = 0; i < cart.size(); ++i) {
        if (cart[i].itemId == id) {
            cart[i].quantity += quantity;
            cout << "Cart quantity updated.\n";
            return;
        }
    }
    CartItem c;
    c.itemId = id;
    c.name = items[index].name;
    c.quantity = quantity;
    c.price = items[index].price;
    cart.push_back(c);
    cout << "Item added to cart.\n";
}

void checkout(Account& account, vector<CartItem>& cart) {
    if (cart.empty()) {
        cout << "Your cart is empty.\n";
        return;
    }
    vector<Item> inventory = loadInventory();
    double total = 0.0;
    for (size_t i = 0; i < cart.size(); ++i) {
        int index = findItemIndex(inventory, cart[i].itemId);
        if (index == -1 || !inventory[index].available ||
            inventory[index].quantity < cart[i].quantity) {
            cout << "Stock changed for " << cart[i].name
                 << ". Please review your cart.\n";
            return;
        }
        total += cart[i].price * cart[i].quantity;
    }
    viewCart(cart);
    cout << "Wallet balance: " << fixed << setprecision(2) << account.balance << '\n';
    if (account.balance < total) {
        cout << "Insufficient wallet balance. Please add funds first.\n";
        return;
    }
    string confirm = readNonEmpty("Confirm checkout? (y/n): ");
    if (confirm != "y" && confirm != "Y") {
        cout << "Checkout cancelled.\n";
        return;
    }
    for (size_t i = 0; i < cart.size(); ++i) {
        int index = findItemIndex(inventory, cart[i].itemId);
        inventory[index].quantity -= cart[i].quantity;
    }
    account.balance -= total;
    vector<Account> records = loadAccounts(RECORDS_FILE);
    bool savedAccount = false;
    for (size_t i = 0; i < records.size(); ++i) {
        if (records[i].email == account.email) {
            records[i].balance = account.balance;
            savedAccount = true;
            break;
        }
    }
    if (!saveInventory(inventory) || !savedAccount || !saveAccounts(records, RECORDS_FILE)) {
        cout << "A save error occurred. Contact the system administrator before retrying.\n";
        return;
    }
    cart.clear();
    cout << "Checkout successful. Thank you!\n";
}

void walletMenu(Account& account) {
    int choice;
    do {
        cout << "\n================ E-WALLET ================\n"
             << "Current balance: " << fixed << setprecision(2) << account.balance << '\n'
             << "1. Add funds (demo)\n2. View balance\n3. Back\n";
        choice = readInt("Choose: ", 1, 3);
        if (choice == 1) {
            double amount = readMoney("Amount to add: ", 0.01);
            account.balance += amount;
            vector<Account> records = loadAccounts(RECORDS_FILE);
            for (size_t i = 0; i < records.size(); ++i)
                if (records[i].email == account.email) records[i].balance = account.balance;
            if (saveAccounts(records, RECORDS_FILE))
                cout << "Funds added. New balance: " << fixed << setprecision(2) << account.balance << '\n';
            else
                cout << "Could not save wallet balance.\n";
        } else if (choice == 2) {
            cout << "Wallet balance: " << fixed << setprecision(2) << account.balance << '\n';
        }
    } while (choice != 3);
}

void userMenu(Account& account) {
    vector<CartItem> cart;
    int choice;
    do {
        cout << "\n============================================\n"
             << "          STUDENT / TEACHER MENU\n"
             << "============================================\n"
             << "Welcome, " << account.username << '\n'
             << "1. Browse inventory\n2. Browse services\n"
             << "3. Add item to cart\n4. View cart\n"
             << "5. Checkout\n6. E-wallet\n7. Logout\n";
        choice = readInt("Choose: ", 1, 7);
        if (choice == 1) showInventory(loadInventory());
        else if (choice == 2) showServices();
        else if (choice == 3) addToCart(cart);
        else if (choice == 4) viewCart(cart);
        else if (choice == 5) checkout(account, cart);
        else if (choice == 6) walletMenu(account);
    } while (choice != 7);
}

void registerAccount() {
    Account a;
    cout << "\n================ REGISTRATION ================\n";
    a.username = readNonEmpty("Username (no spaces): ");
    a.email = readNonEmpty("Email: ");
    if (accountExists(a.email, a.username)) {
        cout << "Email or username already exists.\n";
        return;
    }
    a.password = readNonEmpty("Password: ");
    cout << "\nCategories:\n1. College\n2. Senior High School\n3. Teacher\n4. PWD\n";
    a.category = readInt("Choose category: ", 1, 4);
    a.role = "user";
    a.status = "active";
    a.balance = 0.0;
    vector<Account> pending = loadAccounts(PENDING_FILE);
    pending.push_back(a);
    if (saveAccounts(pending, PENDING_FILE))
        cout << "Registration submitted. Wait for Super Admin approval before logging in.\n";
    else
        cout << "Could not save registration.\n";
}

void login() {
    string email = readNonEmpty("Email: ");
    string password = readNonEmpty("Password: ");
    vector<Account> records = loadAccounts(RECORDS_FILE);
    for (size_t i = 0; i < records.size(); ++i) {
        if (records[i].email == email && records[i].password == password) {
            if (records[i].status == "banned") {
                cout << "This account is currently deactivated. Contact the administrator.\n";
                return;
            }
            cout << "\nLogin successful. Welcome, " << records[i].username << "!\n";
            if (records[i].role == "superadmin") superAdminMenu();
            else if (records[i].role == "admin") adminMenu();
            else userMenu(records[i]);
            return;
        }
    }
    cout << "Login failed. Check your email and password.\n";
}

void ensureStarterFiles() {
    ifstream records(RECORDS_FILE.c_str());
    if (!records.good()) {
        ofstream create(RECORDS_FILE.c_str());
        // First-run default account. Change this password after testing.
        create << "superadmin@ebais.local|Admin123!|SuperAdmin|superadmin|0|active|0.00\n";
        cout << "\nA default Super Admin account was created:\n"
             << "Email: superadmin@ebais.local\nPassword: Admin123!\n"
             << "Change these credentials before using real data.\n";
    }
    ifstream pending(PENDING_FILE.c_str());
    if (!pending.good()) {
        ofstream create(PENDING_FILE.c_str());
    }
    ifstream inventory(INVENTORY_FILE.c_str());
    if (!inventory.good()) {
        ofstream create(INVENTORY_FILE.c_str());
    }
}

int main() {
    ensureStarterFiles();
    int choice;
    do {
        cout << "\n====================================================\n"
             << "             CAVITE STATE UNIVERSITY\n"
             << "                    CCAT CAMPUS\n"
             << "     EXTERNAL BUSINESS AFFAIRS INVENTORY SYSTEM\n"
             << "====================================================\n"
             << "1. Login\n2. Register\n3. Exit\n";
        choice = readInt("Please enter your choice: ", 1, 3);
        if (choice == 1) login();
        else if (choice == 2) registerAccount();
        else cout << "Thank you for using EBAIS!\n";
    } while (choice != 3);
    return 0;
}
