#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <ctime>
#include <cctype>
#include <cstdlib>
#include <iomanip>
using namespace std;

const int MAX_PATIENTS = 200;
const int MAX_APPTS    = 200;
const string PATIENT_FILE = "patients.txt";
const string APPT_FILE    = "appointments.txt";

const int WAITING = 0;
const int IN_CONSULTATION = 1;
const int COMPLETED = 2;

struct Patient {
    int    id;
    string name;
    int    age;
    char   sex;
    string purok;
    string contact;
    string complaint;
    float  temperature;
    int    category;
    bool   isPriority;
    int    level;
    int    queueSeq;
    int    status;
    string date;
};

struct Appointment {
    int    patientId;
    string date;
    string service;
};

Patient*     patients[MAX_PATIENTS];
Appointment* appts[MAX_APPTS];
int patientCount = 0;
int apptCount = 0;
int nextId = 1;
int counters[3] = {0, 0, 0};
const char PREFIX[3] = {'E', 'P', 'R'};
string today;

string getToday();
string cleanText(string s);
int    readInt(const string& prompt, int minVal, int maxVal);
float  readFloat(const string& prompt, float minVal, float maxVal);
string readText(const string& prompt);
bool   validDate(const string& d);
string statusText(int status);
string categoryText(int category);
string queueLabel(const Patient* p);
int    findPatientIndex(int id);
int    buildQueue(Patient* out[]);
void   sortQueue(Patient* arr[], int n);
void   sortAppointments();
void   registerPatient();
void   showQueue();
void   callNextPatient();
void   completeConsultation();
void   scheduleAppointment();
void   showAppointments();
void   searchPatient();
void   dailyReport();
void   saveData();
void   loadData();
void   cleanup();
void   showMenu();

string getToday() {
    time_t now = time(0);
    tm* t = localtime(&now);
    char buf[11];
    strftime(buf, sizeof(buf), "%Y-%m-%d", t);
    return string(buf);
}

string cleanText(string s) {
    for (size_t i = 0; i < s.length(); i++) {
        if (s[i] == '|') s[i] = '/';
    }
    return s;
}

int readInt(const string& prompt, int minVal, int maxVal) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value && value >= minVal && value <= maxVal) {
            cin.ignore(1000, '\n');
            return value;
        }
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "  Invalid input. Enter a number from " << minVal << " to " << maxVal << ".\n";
    }
}

float readFloat(const string& prompt, float minVal, float maxVal) {
    float value;
    while (true) {
        cout << prompt;
        if (cin >> value && value >= minVal && value <= maxVal) {
            cin.ignore(1000, '\n');
            return value;
        }
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "  Invalid input. Enter a value from " << minVal << " to " << maxVal << ".\n";
    }
}

string readText(const string& prompt) {
    string s;
    while (true) {
        cout << prompt;
        getline(cin, s);
        if (!s.empty()) return cleanText(s);
        cout << "  This field cannot be empty.\n";
    }
}

bool validDate(const string& d) {
    if (d.length() != 10 || d[4] != '-' || d[7] != '-') return false;
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (d[i] < '0' || d[i] > '9') return false;
    }
    int month = atoi(d.substr(5, 2).c_str());
    int day = atoi(d.substr(8, 2).c_str());
    return (month >= 1 && month <= 12 && day >= 1 && day <= 31);
}

string statusText(int status) {
    switch (status) {
        case WAITING:         return "Waiting";
        case IN_CONSULTATION: return "In Consultation";
        case COMPLETED:       return "Completed";
        default:              return "Unknown";
    }
}

string categoryText(int category) {
    switch (category) {
        case 1: return "Regular";
        case 2: return "Senior";
        case 3: return "PWD";
        case 4: return "Pregnant";
        case 5: return "Infant";
        case 6: return "Emergency";
        default: return "Unknown";
    }
}

string queueLabel(const Patient* p) {
    ostringstream out;
    out << PREFIX[p->level] << "-" << setw(3) << setfill('0') << p->queueSeq;
    return out.str();
}

int findPatientIndex(int id) {
    for (int i = 0; i < patientCount; i++) {
        if (patients[i]->id == id) return i;
    }
    return -1;
}

int buildQueue(Patient* out[]) {
    int n = 0;
    for (int i = 0; i < patientCount; i++) {
        if (patients[i]->date == today && patients[i]->status != COMPLETED) {
            out[n++] = patients[i];
        }
    }
    return n;
}

void sortQueue(Patient* arr[], int n) {
    for (int i = 0; i < n - 1; i++) {
        int best = i;
        for (int j = i + 1; j < n; j++) {
            if (arr[j]->level < arr[best]->level ||
                (arr[j]->level == arr[best]->level && arr[j]->queueSeq < arr[best]->queueSeq)) {
                best = j;
            }
        }
        if (best != i) {
            Patient* temp = arr[i];
            arr[i] = arr[best];
            arr[best] = temp;
        }
    }
}

void sortAppointments() {
    for (int i = 0; i < apptCount - 1; i++) {
        for (int j = 0; j < apptCount - i - 1; j++) {
            if (appts[j]->date > appts[j + 1]->date) {
                Appointment* temp = appts[j];
                appts[j] = appts[j + 1];
                appts[j + 1] = temp;
            }
        }
    }
}


void registerPatient() {
    cout << "\n--- PATIENT REGISTRATION ---\n";
    if (patientCount >= MAX_PATIENTS) {
        cout << "Record storage is full.\n";
        return;
    }

    Patient* p = new Patient;
    p->id = nextId;
    p->name = readText("Full name: ");
    p->age = readInt("Age (0-120): ", 0, 120);

    while (true) {
        string s = readText("Sex (M/F): ");
        char c = toupper(s[0]);
        if (s.length() == 1 && (c == 'M' || c == 'F')) {
            p->sex = c;
            break;
        }
        cout << "  Enter M or F only.\n";
    }

    p->purok = readText("Purok / address: ");
    p->contact = readText("Contact number: ");
    p->complaint = readText("Chief complaint: ");
    p->temperature = readFloat("Temperature in C (30-45): ", 30.0f, 45.0f);

    cout << "Category:\n"
         << "  1 Regular\n  2 Senior\n  3 PWD\n  4 Pregnant\n  5 Infant\n  6 Emergency\n";
    p->category = readInt("Choose (1-6): ", 1, 6);

    bool autoSenior = (p->age >= 60);
    bool autoInfant = (p->age <= 1);
    if (p->category == 1 && autoSenior) p->category = 2;
    if (p->category == 1 && autoInfant) p->category = 5;

    switch (p->category) {
        case 6:  p->level = 0; break;
        case 1:  p->level = 2; break;
        default: p->level = 1; break;
    }
    p->isPriority = (p->level < 2);

    counters[p->level]++;
    p->queueSeq = counters[p->level];
    p->status = WAITING;
    p->date = today;

    patients[patientCount++] = p;
    nextId++;

    Patient* queueView[MAX_PATIENTS];
    int n = buildQueue(queueView);
    sortQueue(queueView, n);
    int position = 0;
    for (int i = 0; i < n; i++) {
        if (queueView[i] == p) position = i + 1;
    }
    int ahead = position - 1;

    cout << "\nRegistered successfully!\n"
         << "  Patient ID   : " << p->id << "\n"
         << "  Category     : " << categoryText(p->category)
         << (p->isPriority ? " (PRIORITY)" : "") << "\n"
         << "  Queue number : " << queueLabel(p) << "\n"
         << "  Patients ahead of you: " << ahead << "\n";

    saveData();
}

void showQueue() {
    cout << "\n--- QUEUE MONITORING (" << today << ") ---\n";
    Patient* queueView[MAX_PATIENTS];
    int n = buildQueue(queueView);
    sortQueue(queueView, n);

    if (n == 0) {
        cout << "No patients in the queue.\n";
        return;
    }

    bool anyServing = false;
    for (int i = 0; i < n; i++) {
        if (queueView[i]->status == IN_CONSULTATION) {
            cout << "NOW SERVING: " << queueLabel(queueView[i]) << " - "
                 << queueView[i]->name << "\n";
            anyServing = true;
        }
    }
    if (!anyServing) cout << "NOW SERVING: (none)\n";

    cout << "\n" << left << setfill(' ')
         << setw(4)  << "#"
         << setw(9)  << "Queue"
         << setw(24) << "Name"
         << setw(11) << "Category"
         << setw(17) << "Status" << "\n";
    cout << string(65, '-') << "\n";

    int waitingCount = 0;
    for (int i = 0; i < n; i++) {
        Patient* p = queueView[i];
        cout << setw(4)  << (i + 1)
             << setw(9)  << queueLabel(p)
             << setw(24) << p->name.substr(0, 22)
             << setw(11) << categoryText(p->category)
             << setw(17) << statusText(p->status) << "\n";
        if (p->status == WAITING) waitingCount++;
    }
    cout << "\nTotal waiting: " << waitingCount << "\n";
}

void callNextPatient() {
    cout << "\n--- CALL NEXT PATIENT ---\n";
    Patient* queueView[MAX_PATIENTS];
    int n = buildQueue(queueView);
    sortQueue(queueView, n);

    for (int i = 0; i < n; i++) {
        if (queueView[i]->status == IN_CONSULTATION) {
            cout << "Finish the current consultation first ("
                 << queueLabel(queueView[i]) << " - " << queueView[i]->name << ").\n";
            return;
        }
    }

    for (int i = 0; i < n; i++) {
        if (queueView[i]->status == WAITING) {
            queueView[i]->status = IN_CONSULTATION;
            cout << "Now calling: " << queueLabel(queueView[i]) << " - "
                 << queueView[i]->name << "\n";
            saveData();
            return;
        }
    }
    cout << "No patients are waiting.\n";
}

void completeConsultation() {
    cout << "\n--- COMPLETE CONSULTATION ---\n";
    for (int i = 0; i < patientCount; i++) {
        Patient* p = patients[i];
        if (p->date == today && p->status == IN_CONSULTATION) {
            p->status = COMPLETED;
            cout << queueLabel(p) << " - " << p->name << " is now Completed.\n";
            saveData();
            return;
        }
    }
    cout << "No patient is currently in consultation.\n";
}

void scheduleAppointment() {
    cout << "\n--- SCHEDULE APPOINTMENT ---\n";
    if (apptCount >= MAX_APPTS) {
        cout << "Appointment storage is full.\n";
        return;
    }

    int id = readInt("Patient ID: ", 1, 1000000);
    int idx = findPatientIndex(id);
    if (idx == -1) {
        cout << "Patient ID not found. Register the patient first.\n";
        return;
    }
    cout << "Patient: " << patients[idx]->name << "\n";

    string date;
    while (true) {
        date = readText("Appointment date (YYYY-MM-DD): ");
        if (validDate(date)) break;
        cout << "  Invalid date format.\n";
    }
    if (date < today) {
        cout << "That date has already passed.\n";
        return;
    }

    cout << "Service:\n  1 Prenatal\n  2 Immunization\n  3 Follow-up checkup\n  4 Other\n";
    int choice = readInt("Choose (1-4): ", 1, 4);
    string service;
    switch (choice) {
        case 1: service = "Prenatal"; break;
        case 2: service = "Immunization"; break;
        case 3: service = "Follow-up checkup"; break;
        default: service = "Other"; break;
    }

    Appointment* a = new Appointment;
    a->patientId = id;
    a->date = date;
    a->service = service;
    appts[apptCount++] = a;

    sortAppointments();
    cout << "Appointment recorded for " << date << " (" << service << ").\n";
    saveData();
}

void showAppointments() {
    cout << "\n--- SCHEDULED APPOINTMENTS ---\n";
    if (apptCount == 0) {
        cout << "No appointments scheduled.\n";
        return;
    }
    sortAppointments();
    cout << left << setfill(' ')
         << setw(12) << "Date"
         << setw(8)  << "ID"
         << setw(24) << "Patient"
         << setw(20) << "Service" << "\n";
    cout << string(64, '-') << "\n";
    for (int i = 0; i < apptCount; i++) {
        int idx = findPatientIndex(appts[i]->patientId);
        string name = (idx != -1) ? patients[idx]->name : "(unknown)";
        cout << setw(12) << appts[i]->date
             << setw(8)  << appts[i]->patientId
             << setw(24) << name.substr(0, 22)
             << setw(20) << appts[i]->service << "\n";
    }
}

void searchPatient() {
    cout << "\n--- PATIENT SEARCH ---\n";
    int id = readInt("Enter Patient ID: ", 1, 1000000);
    int idx = findPatientIndex(id);
    if (idx == -1) {
        cout << "No patient found with ID " << id << ".\n";
        return;
    }

    Patient* p = patients[idx];
    cout << "\nPatient ID   : " << p->id
         << "\nName         : " << p->name
         << "\nAge / Sex    : " << p->age << " / " << p->sex
         << "\nPurok        : " << p->purok
         << "\nContact      : " << p->contact
         << "\nComplaint    : " << p->complaint
         << "\nTemperature  : " << fixed << setprecision(1) << p->temperature << " C"
         << "\nCategory     : " << categoryText(p->category)
         << "\nLast visit   : " << p->date
         << "\nQueue number : " << queueLabel(p)
         << "\nStatus       : " << statusText(p->status) << "\n";

    bool found = false;
    for (int i = 0; i < apptCount; i++) {
        if (appts[i]->patientId == id) {
            if (!found) cout << "Appointments :\n";
            cout << "   - " << appts[i]->date << "  " << appts[i]->service << "\n";
            found = true;
        }
    }
    if (!found) cout << "Appointments : none\n";
}

// 7. Daily Report
void dailyReport() {
    int registered = 0, waiting = 0, inConsult = 0, served = 0, priority = 0;
    for (int i = 0; i < patientCount; i++) {
        if (patients[i]->date != today) continue;
        registered++;
        if (patients[i]->isPriority) priority++;
        switch (patients[i]->status) {
            case WAITING:         waiting++;   break;
            case IN_CONSULTATION: inConsult++; break;
            case COMPLETED:       served++;    break;
        }
    }
    int apptToday = 0;
    for (int i = 0; i < apptCount; i++) {
        if (appts[i]->date == today) apptToday++;
    }

    cout << "\n=== DAILY REPORT: " << today << " ===\n"
         << "Registered patients   : " << registered << "\n"
         << "  Priority patients   : " << priority << "\n"
         << "Served (Completed)    : " << served << "\n"
         << "In consultation       : " << inConsult << "\n"
         << "Still waiting         : " << waiting << "\n"
         << "Appointments today    : " << apptToday << "\n"
         << "==============================\n";
}

void saveData() {
    ofstream pf(PATIENT_FILE.c_str());
    for (int i = 0; i < patientCount; i++) {
        Patient* p = patients[i];
        pf << p->id << '|' << p->name << '|' << p->age << '|' << p->sex << '|'
           << p->purok << '|' << p->contact << '|' << p->complaint << '|'
           << p->temperature << '|' << p->category << '|' << p->level << '|'
           << p->queueSeq << '|' << p->status << '|' << p->date << '\n';
    }
    pf.close();

    ofstream af(APPT_FILE.c_str());
    for (int i = 0; i < apptCount; i++) {
        af << appts[i]->patientId << '|' << appts[i]->date << '|'
           << appts[i]->service << '\n';
    }
    af.close();
}

void loadData() {
    ifstream pf(PATIENT_FILE.c_str());
    string line;
    while (pf && getline(pf, line) && patientCount < MAX_PATIENTS) {
        if (line.empty()) continue;
        istringstream ss(line);
        string f[13];
        bool ok = true;
        for (int i = 0; i < 13; i++) {
            if (!getline(ss, f[i], '|')) { ok = false; break; }
        }
        if (!ok) continue;

        Patient* p = new Patient;
        p->id = atoi(f[0].c_str());
        p->name = f[1];
        p->age = atoi(f[2].c_str());
        p->sex = f[3].empty() ? 'M' : f[3][0];
        p->purok = f[4];
        p->contact = f[5];
        p->complaint = f[6];
        p->temperature = (float)atof(f[7].c_str());
        p->category = atoi(f[8].c_str());
        p->level = atoi(f[9].c_str());
        p->queueSeq = atoi(f[10].c_str());
        p->status = atoi(f[11].c_str());
        p->date = f[12];
        p->isPriority = (p->level < 2);

        patients[patientCount++] = p;
        if (p->id >= nextId) nextId = p->id + 1;
        if (p->date == today && p->queueSeq > counters[p->level]) {
            counters[p->level] = p->queueSeq;
        }
    }
    pf.close();

    ifstream af(APPT_FILE.c_str());
    while (af && getline(af, line) && apptCount < MAX_APPTS) {
        if (line.empty()) continue;
        istringstream ss(line);
        string id, date, service;
        if (!getline(ss, id, '|') || !getline(ss, date, '|') || !getline(ss, service, '|')) {
            continue;
        }
        Appointment* a = new Appointment;
        a->patientId = atoi(id.c_str());
        a->date = date;
        a->service = service;
        appts[apptCount++] = a;
    }
    af.close();
}

void cleanup() {
    for (int i = 0; i < patientCount; i++) delete patients[i];
    for (int i = 0; i < apptCount; i++) delete appts[i];
    patientCount = 0;
    apptCount = 0;
}

void showMenu() {
    cout << "\n==============================================\n"
         << "  BARANGAY HEALTH CENTER QUEUE SYSTEM\n"
         << "  Date: " << today << "\n"
         << "==============================================\n"
         << "  1. Register Patient\n"
         << "  2. View Queue\n"
         << "  3. Call Next Patient\n"
         << "  4. Complete Consultation\n"
         << "  5. Schedule Appointment\n"
         << "  6. View Appointments\n"
         << "  7. Search Patient (by ID)\n"
         << "  8. Daily Report\n"
         << "  0. Exit\n"
         << "----------------------------------------------\n";
}

int main() {
    today = getToday();
    loadData();

    int choice;
    do {
        showMenu();
        choice = readInt("Enter choice: ", 0, 8);

        switch (choice) {
            case 1: registerPatient();       break;
            case 2: showQueue();             break;
            case 3: callNextPatient();       break;
            case 4: completeConsultation();  break;
            case 5: scheduleAppointment();   break;
            case 6: showAppointments();      break;
            case 7: searchPatient();         break;
            case 8: dailyReport();           break;
            case 0:
                saveData();
                cout << "\nData saved. Thank you and stay healthy!\n";
                break;
        }
    } while (choice != 0);

    cleanup();
    return 0;
}
