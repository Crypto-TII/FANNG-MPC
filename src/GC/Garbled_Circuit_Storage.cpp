/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#include "Garbled_Circuit_Storage.h"
#include "DatabaseControllers/Thread_Windows.h"
#include <limits>
#include <mutex>

using namespace std;

// The threads of a process share the circuit files: one at a time reads, writes or appends
static mutex circuit_file_mutex;

pair<int, int> Garbled_Circuit_Storage::window_for(const string &rows) const
{
    auto it = my_windows.find(rows);
    return it == my_windows.end() ? make_pair(-1, numeric_limits<int>::max()) : it->second;
}

shared_ptr<Garbled_Circuit_Storage> Garbled_Circuit_Storage::create_from_config_file(unsigned int player_number)
{
    auto config = Storage_Config(player_number);
    switch (config.get_general_storage_type())
    {
    case General_storage_type::MySQL_Storage_Type: {
        int insert_batch_size = config.get_mysql_insert_batch_size();
        auto controller = make_shared<MySQL_Controller>(config.get_mysql_url(), config.get_mysql_user(),
                                                        config.get_mysql_password(), config.get_mysql_database());
        return make_shared<MySQL_Garbled_Circuit_Storage>(controller, insert_batch_size);
    }
    case General_storage_type::File_System_Garbled_Circuit_Storage_Type:
        return make_shared<File_System_Garbled_Circuit_Storage>(config.get_file_system_storage_directory());
    default:
        return nullptr;
    }
}

void File_System_Garbled_Circuit_Storage::save(const vector<Base_Garbled_Circuit> &garbled_circuits,
                                               const Choicebits &choicebits, unsigned int circuit_number,
                                               unsigned int player_number)
{
    lock_guard<mutex> guard(circuit_file_mutex);
    for (const Base_Garbled_Circuit &circuit : garbled_circuits)
    {
        const string serialized_garbled_circuit = serialize_garbled_circuit(circuit);
        const string serialized_choicebits = choicebits.to_string();
        unsigned int circuit_id = get_next_circuit_id(player_number, circuit_number);
        write_in_file(circuit_id, player_number, circuit_number, serialized_choicebits, serialized_garbled_circuit);
    }
}

void File_System_Garbled_Circuit_Storage::write_in_file(unsigned int circuit_id, unsigned int player_number,
                                                        unsigned int circuit_number,
                                                        const string &serialized_choicebits,
                                                        const string &serialized_garbled_circuit)
{

    string output_path = build_file_path(player_number, circuit_number);
    ofstream file;
    file.open(output_path, ios_base::app);

    if (!file)
    {
        throw file_error(output_path);
    }

    string circuit_as_json = serialized_garbled_circuit;

    circuit_as_json.erase(std::remove(circuit_as_json.begin(), circuit_as_json.end(), '\n'), circuit_as_json.end());
    circuit_as_json.erase(std::remove(circuit_as_json.begin(), circuit_as_json.end(), ' '), circuit_as_json.end());

    unsigned int used = 0;
    file << (int)circuit_id << ";";
    file << (int)player_number << ";";
    file << (int)circuit_number << ";";
    file << circuit_as_json << ";";
    file << serialized_choicebits << ";";
    file << used << endl;
    file.close();
}

string File_System_Garbled_Circuit_Storage::build_file_path(unsigned int player_number, unsigned int circuit_number)
{
    string filename = FILES_BASE_NAME;
    filename.append(to_string(circuit_number));
    filename.append("-P");
    filename.append(to_string(player_number));

    if (directory_name.empty())
    {
        return filename;
    }

    return directory_name + "/" + filename;
}

unsigned int File_System_Garbled_Circuit_Storage::get_next_circuit_id(unsigned int player_number,
                                                                      unsigned int circuit_number)
{
    string path = build_file_path(player_number, circuit_number);
    ifstream file;
    file.open(path, ios_base::app);

    string line;
    string last_circuit_id;

    while (getline(file, line))
    {
        stringstream ss(line);
        getline(ss, last_circuit_id, ',');
    }

    if (last_circuit_id.empty())
    {
        return 0;
    }

    return stoi(last_circuit_id) + 1;
}

void File_System_Garbled_Circuit_Storage::overwrite_file_with_lines(vector<string> lines, const string &path) const
{
    ofstream output_file(path);
    ostream_iterator<string> output_iterator(output_file, "\n");
    copy(lines.begin(), lines.end(), output_iterator);
}

File_System_Garbled_Circuit_Storage::Row::Row(const string &line)
{
    stringstream ss(line);
    getline(ss, id, ';');
    getline(ss, player_number, ';');
    getline(ss, circuit_number, ';');
    getline(ss, content, ';');
    getline(ss, choicebits, ';');
    getline(ss, used, ';');
}

bool File_System_Garbled_Circuit_Storage::Row::is_unused(const Choicebits &choicebits, unsigned int circuit_number,
                                                         unsigned int player_number) const
{
    return used == "0" && this->player_number == to_string(player_number) &&
           this->circuit_number == to_string(circuit_number) && this->choicebits == choicebits.to_string();
}

long File_System_Garbled_Circuit_Storage::use_thread_window(const Choicebits &choicebits, unsigned int circuit_number,
                                                            unsigned int player_number)
{
    string path = build_file_path(player_number, circuit_number);
    if (number_of_threads <= 1 || my_windows.count(path))
        return -1;
    lock_guard<mutex> guard(circuit_file_mutex);
    vector<int> ids;
    ifstream file(path);
    string line;
    while (getline(file, line))
    {
        Row row(line);
        if (row.is_unused(choicebits, circuit_number, player_number))
            ids.push_back(stoi(row.id));
    }
    pair<int, int> window;
    long rows = thread_window(path, 1, thread_number, number_of_threads, [&]() { return (long)ids.size(); },
                              [&](long position) { return ids.at(position); }, window);
    my_windows[path] = window;
    return rows;
}

vector<Base_Garbled_Circuit> File_System_Garbled_Circuit_Storage::read(unsigned int number_of_circuits,
                                                                       const Choicebits &choicebits,
                                                                       unsigned int circuit_number,
                                                                       unsigned int player_number)
{
    lock_guard<mutex> guard(circuit_file_mutex);
    string path = build_file_path(player_number, circuit_number);
    ifstream file;
    file.open(path, ios_base::app);

    if (!file)
    {
        throw file_error(path);
    }

    string line;
    vector<Base_Garbled_Circuit> circuits;
    vector<string> updated_lines;
    const pair<int, int> window = window_for(path);

    while (getline(file, line))
    {
        Row row(line);
        if (row.is_unused(choicebits, circuit_number, player_number) && circuits.size() < number_of_circuits &&
            stoi(row.id) > window.first && stoi(row.id) <= window.second)
        {
            circuits.push_back(deserialize_garbled_circuit(row.content));
            updated_lines.push_back(row.id + ";" + row.player_number + ";" + row.circuit_number + ";" + row.content +
                                    ";" + row.choicebits + ";1");
        }
        else
        {
            updated_lines.push_back(line);
        }
    }

    file.close();

    if (circuits.size() < number_of_circuits)
    {
        throw Not_Enough_Garbled_Circuits(circuits.size(), number_of_circuits);
    }

    overwrite_file_with_lines(updated_lines, path);

    return circuits;
}

void MySQL_Garbled_Circuit_Storage::save(const vector<Base_Garbled_Circuit> &garbled_circuits,
                                         const Choicebits &choicebits, unsigned int circuit_number,
                                         unsigned int player_number)
{

    if (insert_batch_size > 1000)
    {
        throw Batch_insert_size_too_big(insert_batch_size);
    }

    vector<string> serialized_garbled_circuits(garbled_circuits.size());

    const string INSERT_BASE_QUERY =
        "INSERT INTO garbled_circuit (PLAYER, CIRCUIT_NUMBER, CIRCUIT_CONTENT, CHOICEBITS) VALUES ";
    string query = INSERT_BASE_QUERY;
    int current_batch_size = 0;
    auto garbled_circuit_iterator = garbled_circuits.begin();
    while ((current_batch_size < insert_batch_size) && (garbled_circuit_iterator != garbled_circuits.end()))
    {
        const Base_Garbled_Circuit current_circuit = *garbled_circuit_iterator;

        query += format_circuit_insert_row(choicebits, circuit_number, player_number, current_circuit);
        ++current_batch_size;
        ++garbled_circuit_iterator;

        bool batch_is_full = current_batch_size == insert_batch_size;
        bool are_no_circuits_to_insert = garbled_circuit_iterator == garbled_circuits.end();
        if (batch_is_full || are_no_circuits_to_insert)
        {
            query[query.size() - 1] = ';';
            unique_ptr<sql::Statement>{controller->connection->createStatement()}->execute(query);
            current_batch_size = 0;
            query = INSERT_BASE_QUERY;
        }
    }
}

string MySQL_Garbled_Circuit_Storage::format_circuit_insert_row(const Choicebits &choicebits,
                                                                unsigned int circuit_number, unsigned int player_number,
                                                                const Base_Garbled_Circuit &garbled_circuit) const
{
    return "(" + to_string(player_number) + "," + to_string(circuit_number) + ",'" +
           serialize_garbled_circuit(garbled_circuit) + "','" + choicebits.to_string() + "'),";
}

template <class SBit>
string MySQL_Garbled_Circuit_Storage::format_dabit_insert_row(const Choicebits &choicebits, unsigned int material_type,
                                                              unsigned int player_number,
                                                              const Dabit<SBit> &dabit) const
{
    return "(" + to_string(player_number) + "," + to_string(material_type) + ",'" + serialize_dabit(dabit) + "','" +
           choicebits.to_string() + "'),";
}

string MySQL_Garbled_Circuit_Storage::unused_rows(const string &table, const string &type_column, unsigned int type,
                                                  const Choicebits &choicebits, unsigned int player_number)
{
    return " FROM " + table + " WHERE player = " + to_string(player_number) + " AND " + type_column + " = " +
           to_string(type) + " AND choicebits = '" + choicebits.to_string() + "' AND used = 0";
}

long MySQL_Garbled_Circuit_Storage::use_window(const string &rows)
{
    if (number_of_threads <= 1 || my_windows.count(rows))
        return -1;
    pair<int, int> window;
    long count = thread_window(*controller->connection, rows, 1, thread_number, number_of_threads, window);
    my_windows[rows] = window;
    return count;
}

long MySQL_Garbled_Circuit_Storage::use_thread_window(const Choicebits &choicebits, unsigned int circuit_number,
                                                      unsigned int player_number)
{
    return use_window(unused_rows(GARBLED_CIRCUIT_TABLE, "circuit_number", circuit_number, choicebits, player_number));
}

long MySQL_Garbled_Circuit_Storage::use_dabit_window(const Choicebits &choicebits, unsigned int material_type,
                                                     unsigned int player_number)
{
    return use_window(
        unused_rows(AUTHENTICATED_MATERIAL_TABLE, "material_type", material_type, choicebits, player_number));
}

vector<Base_Garbled_Circuit> MySQL_Garbled_Circuit_Storage::read(unsigned int number_of_circuits,
                                                                 const Choicebits &choicebits,
                                                                 unsigned int circuit_number,
                                                                 unsigned int player_number)
{
    // the tables are MyISAM, without transactions: one lock covers the read and the mark, so no
    // other process takes the same rows in between
    Table_Lock lock(controller->connection, GARBLED_CIRCUIT_TABLE, ignore_share_db_count != 1);
    const string rows =
        unused_rows(GARBLED_CIRCUIT_TABLE, "circuit_number", circuit_number, choicebits, player_number);
    unique_ptr<sql::PreparedStatement> preparedStatement{controller->connection->prepareStatement(
        "SELECT id, circuit_content" + rows + " AND id > ? AND id <= ? ORDER BY id ASC LIMIT ?")};

    preparedStatement->setInt(1, window_for(rows).first);
    preparedStatement->setInt(2, window_for(rows).second);
    preparedStatement->setInt(3, (int)number_of_circuits);

    unique_ptr<sql::ResultSet> response{preparedStatement->executeQuery()};

    vector<string> circuit_ids;
    vector<Base_Garbled_Circuit> circuits;
    while (response->next())
    {
        circuit_ids.push_back(response->getString("id"));
        string serialized_circuit = response->getString("circuit_content");
        Base_Garbled_Circuit circuit = deserialize_garbled_circuit(serialized_circuit);
        circuits.push_back(circuit);
    }

    if (circuits.size() < number_of_circuits)
    {
        throw Not_Enough_Garbled_Circuits(circuits.size(), number_of_circuits);
    }
    if (ignore_share_db_count != 1)
    {
        mark_materials_as_used(circuit_ids, GARBLED_CIRCUIT_TABLE, controller->connection);
    }
    return circuits;
}

MySQL_Garbled_Circuit_Storage::Table_Lock::Table_Lock(shared_ptr<sql::Connection> connection, const string &table,
                                                      bool active)
    : connection(active ? connection : nullptr)
{
    if (this->connection)
        unique_ptr<sql::Statement>{this->connection->createStatement()}->execute("LOCK TABLES " + table + " WRITE");
}

MySQL_Garbled_Circuit_Storage::Table_Lock::~Table_Lock()
{
    if (!connection)
        return;
    try
    {
        unique_ptr<sql::Statement>{connection->createStatement()}->execute("UNLOCK TABLES");
    }
    catch (...) // a destructor must not throw; the server drops the lock with the connection
    {
    }
}

void MySQL_Garbled_Circuit_Storage::mark_materials_as_used(const vector<string> &material_ids, const string &table,
                                                          shared_ptr<sql::Connection> connection)
{
    try
    {
        if (material_ids.empty())
            return;
        string ids_as_string = boost::algorithm::join(material_ids, ", ");
        // the caller holds the table lock (Table_Lock)
        unique_ptr<sql::Statement>{connection->createStatement()}->executeUpdate(
            "UPDATE " + table + " SET used = 1 WHERE id in (" + ids_as_string + ");");
    }
    catch (const std::exception &e)
    {
        throw Error_updating_loaded_circuits_exception(e.what());
    }
}

// dabits db management
template <class SBit>
void MySQL_Garbled_Circuit_Storage::save_dabits(const vector<Dabit<SBit>> &dabits, const Choicebits &choicebits,
                                                unsigned int material_type, unsigned int player_number)
{
    if (insert_batch_size > 1000)
    {
        throw Batch_insert_size_too_big(insert_batch_size);
    }
    vector<string> serialized_dabits(dabits.size());

    const string INSERT_BASE_QUERY =
        "INSERT INTO authenticated_material (PLAYER, MATERIAL_TYPE, MATERIAL, CHOICEBITS) VALUES ";
    string query = INSERT_BASE_QUERY;
    int current_batch_size = 0;
    auto dabits_iterator = dabits.begin();
    while (current_batch_size < insert_batch_size && (dabits_iterator != dabits.end()))
    {
        query += format_dabit_insert_row(choicebits, material_type, player_number,
                                         const_cast<Dabit<SBit> &>(*dabits_iterator));
        ++current_batch_size;
        ++dabits_iterator;

        bool batch_is_full = current_batch_size == insert_batch_size;
        bool are_no_dabits_to_insert = dabits_iterator == dabits.end();
        if (batch_is_full || are_no_dabits_to_insert)
        {
            query[query.size() - 1] = ';';
            unique_ptr<sql::Statement>{controller->connection->createStatement()}->execute(query);
            current_batch_size = 0;
            query = INSERT_BASE_QUERY;
        }
    }
}
template <class SBit>
vector<Dabit<SBit>> MySQL_Garbled_Circuit_Storage::read_dabits(unsigned int number_of_dabits,
                                                               const Choicebits &choicebits,
                                                               unsigned int material_type, unsigned int player_number)
{
    Table_Lock lock(controller->connection, AUTHENTICATED_MATERIAL_TABLE, ignore_dabit_db_count != 1);
    const string rows =
        unused_rows(AUTHENTICATED_MATERIAL_TABLE, "material_type", material_type, choicebits, player_number);
    unique_ptr<sql::PreparedStatement> preparedStatement{controller->connection->prepareStatement(
        "SELECT id, material" + rows + " AND id > ? AND id <= ? ORDER BY id ASC LIMIT ?")};

    preparedStatement->setInt(1, window_for(rows).first);
    preparedStatement->setInt(2, window_for(rows).second);
    preparedStatement->setInt(3, (int)number_of_dabits);

    unique_ptr<sql::ResultSet> response{preparedStatement->executeQuery()};

    vector<string> dabits_ids;
    vector<Dabit<SBit>> dabits;
    while (response->next())
    {
        dabits_ids.push_back(response->getString("id"));
        string serialized_dabit = response->getString("material");
        Dabit<SBit> dabit = deserialize_dabit<SBit>(serialized_dabit);
        dabits.push_back(dabit);
    }

    if (dabits.size() < number_of_dabits)
    {
        throw Not_Enough_Dabits(dabits.size(), number_of_dabits);
    }
    if (ignore_dabit_db_count != 1)
    {
        mark_materials_as_used(dabits_ids, AUTHENTICATED_MATERIAL_TABLE, controller->connection);
    }
    return dabits;
}

template void MySQL_Garbled_Circuit_Storage::save_dabits<aBit>(const vector<Dabit<aBit>> &, const Choicebits &,
                                                               unsigned int, unsigned int);
template void MySQL_Garbled_Circuit_Storage::save_dabits<Share2>(const vector<Dabit<Share2>> &, const Choicebits &,
                                                                 unsigned int, unsigned int);

template vector<Dabit<aBit>> MySQL_Garbled_Circuit_Storage::read_dabits(unsigned int number_of_dabits,
                                                                        const Choicebits &choicebits,
                                                                        unsigned int material_type,
                                                                        unsigned int player_number);

template vector<Dabit<Share2>> MySQL_Garbled_Circuit_Storage::read_dabits(unsigned int number_of_dabits,
                                                                          const Choicebits &choicebits,
                                                                          unsigned int material_type,
                                                                          unsigned int player_number);