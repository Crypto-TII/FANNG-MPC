/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#include "Input_Output_FS.h"
#include "Exceptions/Exceptions.h"
#include "Offline/Material_Run.h"

const int DEBUG_CHANNEL = 0;
const string BASE_PATH = "Data/";

long Input_Output_FS::open_channel(unsigned int channel) {
    cout << "Opening channel " << channel << endl;

    if (channel == DEBUG_CHANNEL) {
        create_debug_channel();
        return 0;
    }

    create_custom_channel(channel);
    return 0;
}

void Input_Output_FS::create_debug_channel() {
    input_channels.insert(std::make_pair(DEBUG_CHANNEL, &cin));
    output_channels.insert(std::make_pair(DEBUG_CHANNEL, &cout));
}

Input_Output_FS::Channel_Type Input_Output_FS::get_type() const {
    cout << "What will the channel be used for? (i/o)" << endl;
    string type;
    cin >> type;
    cout << type << endl;

    if (type.compare("o") == 0) {
        return Channel_Type::Output;
    }
    return Input_Output_FS::Channel_Type::Input;
}

string Input_Output_FS::get_filepath() const {
    cout << "Introduce filepath: " << endl;
    string filepath;
    cin >> filepath;
    cout << filepath << endl;
    return filepath;
}

void Input_Output_FS::create_custom_channel(unsigned int channel) {

    Channel_Type channelType = get_type();
    bool isInput = channelType == Channel_Type::Input;

    string filepath = get_filepath();
    if (isInput) {
        auto *ifs = new ifstream(BASE_PATH + filepath);
        if (!*ifs) {
            delete ifs;
            throw file_error(BASE_PATH + filepath + " cannot be opened for channel " + to_string(channel));
        }
        input_channels.insert(std::make_pair(channel, ifs));
        return;
    }

    auto *ofs = new ofstream(BASE_PATH + filepath);
    if (!*ofs) {
        delete ofs;
        throw file_error(BASE_PATH + filepath + " cannot be opened for channel " + to_string(channel));
    }
    output_channels.insert(std::make_pair(channel, ofs));
}

// Files of channels the program never closed are flushed and closed here, so no output is lost.
Input_Output_FS::~Input_Output_FS() {
    for (auto &c : input_channels)
        if (c.first != DEBUG_CHANNEL)
            delete c.second;
    for (auto &c : output_channels)
        if (c.first != DEBUG_CHANNEL)
            delete c.second;
}

istream &Input_Output_FS::input_stream(unsigned int channel) {
    auto c = input_channels.find(channel);
    if (c == input_channels.end())
        throw file_error("input channel " + to_string(channel) + " is not open");
    return *c->second;
}

ostream &Input_Output_FS::output_stream(unsigned int channel) {
    auto c = output_channels.find(channel);
    if (c == output_channels.end())
        throw file_error("output channel " + to_string(channel) + " is not open");
    return *c->second;
}

void Input_Output_FS::close_channel(unsigned int channel) {
    if (is_input_channel_open(channel)) {
        close_input_channel(channel);
        cout << "Channel " << channel << " closed" << endl;
    } else if (is_output_channel_open(channel)) {
        close_output_channel(channel);
        cout << "Channel " << channel << " closed" << endl;
    } else {
        cout << "Channel " << channel << " already closed before" << endl;
    }
}

bool Input_Output_FS::is_input_channel_open(unsigned int channel) {
    auto input_channel = input_channels.find(channel);
    if (input_channel != input_channels.end()) {
        return true;
    }
    return false;
}

bool Input_Output_FS::is_output_channel_open(unsigned int channel) {
    if (output_channels.find(channel) != output_channels.end()) {
        return true;
    }
    return false;
}

void Input_Output_FS::close_input_channel(unsigned int channel) {
    auto input_channel = input_channels.find(channel);
    if (channel != DEBUG_CHANNEL) {
        delete input_channel->second; // closes the file
    }
    input_channels.erase(input_channel);
    named_inputs.erase(channel);
}

void Input_Output_FS::close_output_channel(unsigned int channel) {
    auto output_channel = output_channels.find(channel);
    if (channel != DEBUG_CHANNEL) {
        delete output_channel->second; // flushes and closes the file
    }
    output_channels.erase(output_channel);
    named_outputs.erase(channel);
}

gfp Input_Output_FS::private_input_gfp(unsigned int channel) {
    istream *is = &input_stream(channel);
    string value;
    *is >> value;
    gfp y;

    regex rational_number_regex("^(-?[0-9]+)(\\.[0-9]+)?$");
    if (!regex_match (value, rational_number_regex))
        throw Invalid_format_exception();

    bool is_decimal = value.find(".") != std::string::npos;
    if (is_decimal){
        double converted_value = stod(value);
        y.assign(converted_value);
    }
    else{
        int converted_value = stoi(value);
        y.assign(converted_value);
    }
    return y;
}

void Input_Output_FS::private_output_gfp(const gfp &output, unsigned int channel) {
    ostream *os = &output_stream(channel);
    output.output(*os, true);
}

gfp Input_Output_FS::public_input_gfp(unsigned int channel) {
    istream *is = &input_stream(channel);
    string value;
    *is >> value;
    gfp y;

    regex rational_number_regex("^(-?[0-9]+)(\\.[0-9]+)?$");
    if (!regex_match (value, rational_number_regex))
        throw Invalid_format_exception();

    bool is_decimal = value.find(".") != std::string::npos;

    if (is_decimal){
        double converted_value = stod(value);
        y.assign(converted_value);
    }
    else{
        int converted_value = stoi(value);
        y.assign(converted_value);
    }

    Update_Checker(y, channel);

    return y;
}

void Input_Output_FS::public_output_gfp(const gfp &output, unsigned int channel) {
    ostream *os = &output_stream(channel);
    output.output(*os, true);
    *os << std::endl;
}

long Input_Output_FS::public_input_int(unsigned int channel) {
    long x;
    istream *is = &input_stream(channel);
    *is >> x;

    // Important to have this call in each version of public_input_gfp
    Update_Checker(x, channel);

    return x;
}

void Input_Output_FS::public_output_int(const long output, unsigned int channel) {
    ostream *os = &output_stream(channel);

    *os << "Output channel " << channel << " : " << output;
    *os << " = 0x" << hex << output << dec << endl;
}

static const string keys_mark = "MAC-keys";

void Input_Output_FS::write_keys(ostream &os, unsigned int channel) {
    if (Share::SD.nmacs > 0 && named_outputs.insert(channel).second)
        os << "\n" << keys_mark << " " << material_run.share_keys() << "\n";
}

/* Shares of a run with other MAC keys are refused here, before they are opened: a failed MAC check would show a
 * player that changed its key the secret in them (MD-Files/keys-between-runs.md). A file can have more than one
 * such line, as when two files were put together.
 */
void Input_Output_FS::compare_keys(istream &is, unsigned int channel) {
    if (Share::SD.nmacs == 0)
        return;
    string found;
    while (named_inputs.count(channel) == 0 || (human && (is >> ws).peek() == keys_mark[0])) {
        string word;
        if (!(is >> word >> found) || word != keys_mark || found != material_run.share_keys())
            throw runtime_error("the shares on channel " + to_string(channel) +
                                " were stored under other MAC keys, or by a version that did not name them: a player that changed its "
                                "key could read the secrets in them. Delete them and store new ones (MD-Files/keys-between-runs.md)");
        named_inputs.insert(channel);
        if (!human)
            is.get(); // the end of the line
    }
}

void Input_Output_FS::output_share(const Share &S, unsigned int channel) {
    ostream *os = &output_stream(channel);

    write_keys(*os, channel);
    S.output(*os, human);
}

Share Input_Output_FS::input_share(unsigned int channel) {
    istream *is = &input_stream(channel);

    compare_keys(*is, channel);
    Share S;
    S.input(*is, human);
    return S;
}

void Input_Output_FS::trigger(Schedule &schedule) {
    printf("Restart requested: Enter a number to proceed\n");
    int i;
    cin >> i;

    // Load new schedule file program streams, using the original
    // program name
    //
    // Here you could define programatically what the new
    // programs you want to run are, by directly editing the
    // public variables in the schedule object.
    unsigned int nthreads = schedule.Load_Programs();
    if (schedule.max_n_threads() < nthreads) {
        throw Processor_Error("Restart requires more threads, cannot do this");
    }
}

void Input_Output_FS::debug_output(const stringstream &ss) {
    printf("%s", ss.str().c_str());
    fflush(stdout);
}

void Input_Output_FS::crash(unsigned int PC, unsigned int thread_num) {
    printf("Crashing in thread %d at PC value %d\n", thread_num, PC);
    throw crash_requested();
}
