/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
Copyright (c) 2017, The University of Bristol, Senate House, Tyndall Avenue, Bristol, BS8 1TH, United Kingdom.
Copyright (c) 2021, COSIC-KU Leuven, Kasteelpark Arenberg 10, bus 2452, B-3001 Leuven-Heverlee, Belgium.


*/

#include <algorithm>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <list>
#include <memory>
#include <sstream>
#include <string>
#include <unistd.h>
#include <vector>
using namespace std;

#include "Mod2Engine/aBitVector2.h"
#include "Offline/Material_Run.h"
#include "OT/aBitVector.h"
#include "System/Networking.h"
#include "System/RunTime.h"
#include "Tools/Crypto.h"
#include "Tools/cpu-support.h"
#include "config.h"

#include "Tools/ezOptionParser.h"
using namespace ez;

void Usage(ezOptionParser &opt)
{
    string usage;
    opt.getUsage(usage);
    cout << usage;
}

void main_logic(vector<int> pns, vector<int> minimums, vector<int> maximums, unsigned int maxI, unsigned int my_number,
                int verbose, int fhefacts, string progname, string memtype, unsigned int portnumbase, bool OT_disable,
                std::function<Input_Output_Base *(void *)> api_constructor, void *api_handle);

extern "C" int run_scale_from_rust(unsigned int portnumbase, char *memtype, int verbose, int fhe_factories,
                                   unsigned int *pns, unsigned int pns_n, int *min, int *max, unsigned char ot_disable,
                                   unsigned int max_i, unsigned int my_number, const char *progname,
                                   void *api_constructor, void *api_handle)
{
    vector<int> pns_vec;
    for (unsigned i = 0; i < pns_n; i++)
    {
        pns_vec.push_back(pns[i]);
    }
    vector<int> min_vec;
    for (unsigned i = 0; i < 3; i++)
    {
        min_vec.push_back(min[i]);
    }
    vector<int> max_vec;
    for (unsigned i = 0; i < 3; i++)
    {
        max_vec.push_back(max[i]);
    }
    typedef Input_Output_Base *(*ConstructorPtr)(void *);
    auto api_constructor_ptr = (ConstructorPtr)api_constructor;
    std::function<Input_Output_Base *(void *)> api_function(api_constructor_ptr);

    try
    {
        std::string progname_cpp(progname);
        std::string memtype_cpp(memtype);
        main_logic(pns_vec, min_vec, max_vec, max_i, my_number, verbose, fhe_factories, progname_cpp, memtype_cpp,
                   portnumbase, ot_disable, api_function, api_handle);
        return 0;
    }
    catch (std::exception &e)
    {
        cerr << e.what() << endl;
        return -1;
    }
}

#ifndef USE_RUST
int main(int argc, const char *argv[])
{
    if (!cpu_is_supported())
    {
        cerr << "This program needs a CPU with AES-NI, PCLMUL, SSE4.1, AVX and BMI2" << endl;
        return 1;
    }

    ezOptionParser opt;

    opt.overview = "Usage of the main Player.x program features.";
    opt.syntax = "./Player.x [OPTIONS] <playernum> <progname>\n";
    opt.example = "./Player-Online.x -m new 0 sample-prog\n"
                  "./Player-Online.x -pn 13000 -min 10,10,10 -max "
                  "1000,1000,10000 0 sample-prog\n"
                  "<progname> defines the *directory* where the program has been "
                  "compiled to\n";

    opt.add("5000", // Default.
            0,      // Required?
            1,      // Number of args expected.
            0,      // Delimiter if expecting multiple args.
            "Port number base to attempt to start connections"
            " from (default: 5000)", // Help description.
            "-pnb",                  // Flag token.
            "-portnumbase"           // Flag token.
    );
    opt.add("",  // Default.
            0,   // Required?
            -1,  // Number of args expected.
            ',', // Delimiter if expecting multiple args.
            "List of portnums, one per player\n"
            "\t  Must be the same on each machine\n"
            "\t  This option overides any defined portnumbase", // Help description.
            "-pns",                                             // Flag token.
            "-portnums"                                         // Flag token.
    );
    opt.add("0", // Default.
            0,   // Required?
            1,   // Number of args expected.
            0,   // Delimiter if expecting multiple args.
            "Set the verbose level.\n"
            "\t  If positive the higher the value the more\n"
            "\t  stuff printed for offline.\n"
            "\t  If negative we print verbose for the online\n"
            "\t  phase", // Help description.
            "-verbose",  // Flag token.
            "-v"         // Flag token.
    );
    opt.add("0", // Default.
            0,   // Required?
            0,   // Number of args expected.
            0,   // Delimiter if expecting multiple args.
            "Disable OT production. Will be faster/less memory, but some operations will not work.\n",
            "-dOT" // Flag token.
    );
    opt.add("empty", // Default.
            0,       // Required?
            1,       // Number of args expected.
            0,       // Delimiter if expecting multiple args.
            "Where to obtain memory, old|empty (default: empty)\n"
            "\t  old: reuse previous memory in Memory-P<i>\n"
            "\t  empty: create new empty memory", // Help description.
            "-m",                                 // Flag token.
            "-memory"                             // Flag token.
    );
    opt.add("0,0,0", // Default.
            0,       // Required?
            3,       // Number of args expected.
            ',',     // Delimiter if expecting multiple args.
            "Do not start online phase until we have\n"
            "\t  m triples, s squares and b bits\n"
            "Must be the same on each machine", // Help description.
            "-min"                              // Flag token.
    );
    opt.add("0,0,0", // Default.
            0,       // Required?
            3,       // Number of args expected.
            ',',     // Delimiter if expecting multiple args.
            "Stop the offline phase when\n"
            "\t  m triples, s squares and b bits\n"
            "have been produced\n"
            "\t  Zero argument means infinity here\n"
            "Must be the same on each machine", // Help description.
            "-max"                              // Flag token.
    );
    opt.add("0", // Default.
            0,   // Required?
            1,   // Number of args expected.
            0,   // Delimiter if expecting multiple args.
            "Similar to -max but for the input queue only",
            "-maxI" // Flag token.
    );
    opt.add("2", // Default.
            0,   // Required?
            1,   // Number of args expected.
            0,   // Delimiter if expecting multiple args.
            "Number of FHE Factories we run in parallel\n",
            "-f",           // Flag token.
            "-fhefactories" // Flag token.
    );

    opt.add("all", // Default.
            0,     // Required?
            1,     // Number of args expected.
            0,     // Delimiter if expecting multiple args.
            "What to run (default: all). Must be the same on each machine\n"
            "\t  all:     make offline material and use it at the same time\n"
            "\t  offline: only make material and store it as one batch\n"
            "\t           -max and -maxI say how much per online thread;\n"
            "\t           -maxI counts input masks per player\n"
            "\t  online:  only use the batch given with -batch",
            "-mode" // Flag token.
    );
    opt.add("",  // Default.
            0,   // Required?
            1,   // Number of args expected.
            0,   // Delimiter if expecting multiple args.
            "The batch to use with -mode online, as printed by -mode offline",
            "-batch" // Flag token.
    );
    opt.add("0", // Default.
            0,   // Required?
            1,   // Number of args expected.
            0,   // Delimiter if expecting multiple args.
            "For -mode offline: how many words of 64 mod-2 triples to make per online thread,\n"
            "\t  for sbit, sregint and circuits. Only for sets without OT (with Data/SharingData2.txt)",
            "-mod2" // Flag token.
    );
    opt.add("0", // Default.
            0,   // Required?
            1,   // Number of args expected.
            0,   // Delimiter if expecting multiple args.
            "For -mode offline: how many daBits to make per online thread, for changes between sint and\n"
            "\t  sbit or sregint",
            "-dabits" // Flag token.
    );
    opt.add("0", // Default.
            0,   // Required?
            1,   // Number of args expected.
            0,   // Delimiter if expecting multiple args.
            "For -mode offline, sets with OT (without Data/SharingData2.txt): how many shared random bits to make per\n"
            "\t  online thread, for random sbit and sregint",
            "-abits" // Flag token.
    );
    opt.add("0", // Default.
            0,   // Required?
            1,   // Number of args expected.
            0,   // Delimiter if expecting multiple args.
            "For -mode offline, sets with OT (without Data/SharingData2.txt): how many AND triples to make per online\n"
            "\t  thread, one per AND of two sbit and 64 per AND of two sregint",
            "-aands" // Flag token.
    );
    opt.add("",  // Default.
            0,   // Required?
            1,   // Number of args expected.
            0,   // Delimiter if expecting multiple args.
            "For -mode offline, sets with OT (without Data/SharingData2.txt): which garbled circuits to make per online\n"
            "\t  thread, as number:how many,number:how many. Example: -circuits 66001:100,7:20",
            "-circuits" // Flag token.
    );
    opt.add("",  // Default.
            0,   // Required?
            1,   // Number of args expected.
            0,   // Delimiter if expecting multiple args.
            "For -mode offline, two players with full threshold: how many DPF items to make per online thread, as\n"
            "\t  bits:how many,bits:how many. Up to 10 bits. Example: -dpfs 4:16000,8:100",
            "-dpfs" // Flag token.
    );
    opt.add("",  // Default.
            0,   // Required?
            1,   // Number of args expected.
            0,   // Delimiter if expecting multiple args.
            "For -mode offline: how many secret orders to make per online thread for Shuffle(n, 'stored') of\n"
            "\t  permutation_lib, as elements:how many,elements:how many. Example: -shuffles 128:10,1024:1",
            "-shuffles" // Flag token.
    );
    opt.add("0", // Default.
            0,   // Required?
            1,   // Number of args expected.
            0,   // Delimiter if expecting multiple args.
            "For -mode offline: how many DPF masks to make per online thread, one per lookup or comparison",
            "-dpf-masks" // Flag token.
    );
    opt.add("0", // Default.
            0,   // Required?
            0,   // Number of args expected.
            0,   // Delimiter if expecting multiple args.
            "Allow stored material from a fake offline phase. Tests only: it protects nothing",
            "-mock-material" // Flag token.
    );

    opt.parse(argc, argv);

    unsigned int my_number;
    int verbose, fhefacts;
    string progname;
    string memtype;
    unsigned int portnumbase;
    bool OT_disable = false;

    vector<string *> allArgs(opt.firstArgs);
    allArgs.insert(allArgs.end(), opt.lastArgs.begin(), opt.lastArgs.end());
    string usage;
    vector<string> badOptions;
    unsigned int i;

    if (allArgs.size() != 3)
    {
        cerr << "ERROR: incorrect number of arguments to Player.x\n";
        cerr << "Arguments given were:\n";
        for (unsigned int j = 1; j < allArgs.size(); j++)
            cout << "'" << *allArgs[j] << "'" << endl;
        opt.getUsage(usage);
        cout << usage;
        return 1;
    }
    else
    {
        my_number = (unsigned int)atoi(allArgs[1]->c_str());
        progname = *allArgs[2];
    }

    if (!opt.gotRequired(badOptions))
    {
        for (i = 0; i < badOptions.size(); ++i)
            cerr << "ERROR: Missing required option " << badOptions[i] << ".";
        opt.getUsage(usage);
        cout << usage;
        return 1;
    }

    if (!opt.gotExpected(badOptions))
    {
        for (i = 0; i < badOptions.size(); ++i)
            cerr << "ERROR: Got unexpected number of arguments for option " << badOptions[i] << ".";
        opt.getUsage(usage);
        cout << usage;
        return 1;
    }

#if return_share_zero || return_triple_zero || return_dabit_zero || reuse_circuit_zero || return_dpf_zero
    cerr << "WARNING: TEST MODE: this build uses zeros, repeated circuits and public DPF keys instead of secret random material "
            "(src/config.h). It is for testing speed and correctness: nothing is private." << endl;
#endif

    vector<int> pns, minimums, maximums;
    int te;
    opt.get("-portnumbase")->getInt(te);
    portnumbase = (unsigned int)te;
    opt.get("-memory")->getString(memtype);
    opt.get("-verbose")->getInt(verbose);
    opt.get("-fhefactories")->getInt(fhefacts);
    opt.get("-pns")->getInts(pns);
    opt.get("-min")->getInts(minimums);
    opt.get("-max")->getInts(maximums);

    if (opt.isSet("-dOT"))
    {
        OT_disable = true;
    }

    int maxI;
    opt.get("-maxI")->getInt(maxI);

    int mod2, dabits;
    opt.get("-dabits")->getInt(dabits);
    opt.get("-mod2")->getInt(mod2);
    int abits, aands;
    opt.get("-abits")->getInt(abits);
    opt.get("-aands")->getInt(aands);
    for (const auto &o : {make_pair("-circuits", &material_run.circuits), make_pair("-dpfs", &material_run.dpfs),
                          make_pair("-shuffles", &material_run.shuffles)})
    {
        string amounts;
        opt.get(o.first)->getString(amounts);
        istringstream list(amounts);
        for (string item; getline(list, item, ',');)
        {
            unsigned int number, amount;
            int end = 0;
            if (sscanf(item.c_str(), "%u:%u%n", &number, &amount, &end) != 2 || (size_t)end != item.size() || amount == 0 ||
                item.find('-') != string::npos || o.second->count(number) != 0)
            {
                cerr << "ERROR: " << o.first << " needs number:how many,number:how many, each number once" << endl;
                return 1;
            }
            (*o.second)[number] = amount;
        }
    }
    int dpf_masks;
    opt.get("-dpf-masks")->getInt(dpf_masks);

    string mode;
    opt.get("-mode")->getString(mode);
    opt.get("-batch")->getString(material_run.batch);
    material_run.mock = opt.isSet("-mock-material");
    if (mode == "offline")
    {
        material_run.mode = Run_Mode::offline;
        if (maximums.size() != 3 || *min_element(maximums.begin(), maximums.end()) < 0 || maxI < 0 ||
            mod2 < 0 || dabits < 0 || abits < 0 || aands < 0 || dpf_masks < 0 || (maximums[0] == 0 && maximums[1] == 0 && maximums[2] == 0 && maxI == 0 && mod2 == 0 && dabits == 0 &&
              abits == 0 && aands == 0 && material_run.circuits.empty() && material_run.dpfs.empty() && dpf_masks == 0 && material_run.shuffles.empty()))
        {
            cerr << "ERROR: -mode offline needs -max m,s,b, -maxI, -mod2, -dabits, -abits, -aands, -circuits, -dpfs, -dpf-masks or -shuffles to say how much to make" << endl;
            return 1;
        }
        copy(maximums.begin(), maximums.end(), material_run.amounts);
        material_run.amounts[3] = maxI;
        material_run.amounts[4] = mod2;
        material_run.amounts[5] = dabits;
        material_run.amounts[6] = abits;
        material_run.amounts[7] = aands;
        material_run.dpf_masks = dpf_masks;
    }
    else if (mode == "online")
    {
        material_run.mode = Run_Mode::online;
    }
    else if (mode != "all")
    {
        cerr << "ERROR: -mode is all, offline or online" << endl;
        return 1;
    }
    if ((mode == "online") != (opt.isSet("-batch") != 0) || (mode == "all" && material_run.mock) ||
        (mode != "offline" && (opt.isSet("-mod2") || opt.isSet("-dabits") || opt.isSet("-abits") || opt.isSet("-aands") || opt.isSet("-circuits") || opt.isSet("-dpfs") || opt.isSet("-dpf-masks") || opt.isSet("-shuffles"))))
    {
        cerr << "ERROR: -batch goes with -mode online, -mod2, -dabits, -abits, -aands, -circuits, -dpfs, -dpf-masks and -shuffles with -mode offline, -mock-material with either" << endl;
        return 1;
    }
    main_logic(pns, minimums, maximums, maxI, my_number, verbose, fhefacts, progname, memtype, portnumbase, OT_disable,
               nullptr, nullptr);
}
#endif

void main_logic(vector<int> pns, vector<int> minimums, vector<int> maximums, unsigned int maxI, unsigned int my_number,
                int verbose, int fhefacts, string progname, string memtype, unsigned int portnumbase, bool OT_disable,
                std::function<Input_Output_Base *(void *)> api_constructor, void *api_handle)
{

    cout << "\nNo FHE Factories " << fhefacts << endl;
    cout << "Port Num Base " << portnumbase << endl;
    cout << "Portnums : ";
    for (unsigned int i = 0; i < pns.size(); i++)
    {
        cout << pns[i] << " ";
    }
    cout << endl;
    cout << "Verbose " << verbose << endl;

    cout << "maxI = " << maxI << endl;
    /******************************************
     *      Setup offline_control_data OCD    *
     *  -Note if you want to programmatically *
     *   change max_triples_sacrifice etc do  *
     *   it here in the call to the OCD       *
     *   constructor                          *
     ******************************************/
    offline_control_data OCD;
    if (minimums.size() < 3 || maximums.size() < 3)
    {
        throw runtime_error("-min and -max need three values each");
    }
    OCD.minm = (unsigned int)minimums[0];
    OCD.mins = (unsigned int)minimums[1];
    OCD.minb = (unsigned int)minimums[2];
    OCD.maxm = (unsigned int)maximums[0];
    OCD.maxs = (unsigned int)maximums[1];
    OCD.maxb = (unsigned int)maximums[2];
    OCD.maxI = (unsigned int)maxI;
    // The offline threads pause or stop at the smaller of -max and the longest list, and the program would wait for ever
    const unsigned long longest[3] = {OCD.mx_triples_sacrifice, OCD.mx_squares_sacrifice, OCD.mx_bits_sacrifice};
    for (unsigned int i = 0; i < 3; i++)
    {
        const unsigned long limit = maximums[i] > 0 ? min<unsigned long>(maximums[i], longest[i]) : longest[i];
        if (minimums[i] > 0 && (unsigned long)minimums[i] > limit)
        {
            throw runtime_error("-min " + to_string(minimums[i]) + " for the " + (i == 0 ? "triples" : i == 1 ? "squares" : "bits") +
                                " can never be reached: the limit from -max and src/config.h is " + to_string(limit));
        }
    }

    cout << "(Min,Max) number of ...\n";
    cout << "\t(" << OCD.minm << ",";
    if (OCD.maxm == 0)
    {
        cout << "infty";
    }
    else
    {
        cout << OCD.maxm;
    }
    cout << ") multiplication triples" << endl;

    cout << "\t(" << OCD.mins << ",";
    if (OCD.maxs == 0)
    {
        cout << "infty";
    }
    else
    {
        cout << OCD.maxs;
    }
    cout << ") square pairs" << endl;

    cout << "\t(" << OCD.minb << ",";
    if (OCD.maxb == 0)
    {
        cout << "infty";
    }
    else
    {
        cout << OCD.maxb;
    }
    cout << ") bits" << endl << endl;

    /*************************************
     *     Initialise the system data    *
     *************************************/
    SystemData SD("Data/NetworkData.txt");
    if (my_number >= SD.n)
    {
        throw data_mismatch();
    }

    if (SD.n != pns.size() && pns.size() != 0)
    {
        throw data_mismatch();
    }

    /*************************************
     *    Initialize the portnums        *
     *************************************/
    vector<unsigned int> portnum(SD.n);
    for (unsigned int i = 0; i < SD.n; i++)
    {
        if (pns.size() == 0)
        {
            portnum[i] = portnumbase + i;
        }
        else
        {
            portnum[i] = (unsigned int)pns[i];
        }
    }

    /*************************************
     * Initialise the secret sharing     *
     * data and the gfp field data       *
     *************************************/
    ifstream inp("Data/SharingData.txt");
    if (inp.fail())
    {
        throw file_error("Data/SharingData.txt");
    }
    bigint p;
    inp >> p;
    cout << "\n\np=" << p << endl;
    gfp::init_field(p);
    ShareData ShD;
    inp >> ShD;
    inp.close();
    if (ShD.M.nplayers() != SD.n)
    {
        throw data_mismatch();
    }
    if (SD.fake_offline == 1)
    {
        ShD.Otype = Fake;
    }
    Share::init_share_data(ShD);

    if (ShD.Etype == HSS && material_run.amounts[4] > 0)
    {
        throw runtime_error("-mod2 is for sets without OT: use -abits, -aands and -circuits here");
    }
    if (ShD.Etype != HSS && (material_run.amounts[6] + material_run.amounts[7] > 0 || !material_run.circuits.empty()))
    {
        throw runtime_error("-abits, -aands and -circuits are for sets with OT: use -mod2 here");
    }
    if (OT_disable && material_run.wants_bits())
    {
        throw runtime_error("-dOT switches off what -dabits, -abits, -aands and -circuits need");
    }
    if (material_run.amounts[5] > 0 && numBits(p) < 64)
    {
        throw runtime_error("-dabits needs a prime of at least 64 bits");
    }
    ShareData2 ShD2;
    if (ShD.Etype != HSS)
    {
        inp.open("Data/SharingData2.txt");
        if (inp.fail())
        {
            throw file_error("Data/SharingData2.txt");
        }
        inp >> ShD2;
        inp.close();
        if (ShD2.M.nplayers() != SD.n)
        {
            throw data_mismatch();
        }
        Share2::init_share_data(ShD2);
        aBitVector2::set_player(my_number);
        cout << "\nUsing Mod2Engine system for the binary circuit processing" << endl;
        cout << "  - This uses Replicated sharing mod 2\n" << endl;
    }
    else
    {
        cout << "\nUsing HSS system for the binary circuit processing" << endl;
        cout << "  - This uses TinyOT/BDOZ style mod 2 sharing\n" << endl;
    }

    // Fix this here so when we instantiate the memory
    // below in creating the machine we know what size
    // to make the default sregint memory
    aBit::set_nplayers(SD.n);

    /*************************************
     *    Load in MAC keys (if any)      *
     *************************************/
    vector<gfp> MacK(Share::SD.nmacs);
    stringstream ss;
    ss << "Data/MKey-" << my_number << ".key";
    inp.open(ss.str().c_str());
    if (inp.fail())
    {
        throw file_error(ss.str());
    }
    for (unsigned int i = 0; i < Share::SD.nmacs; i++)
    {
        inp >> MacK[i];
    }
    inp.close();

    /*************************************
     * Now initialize the FHE data       *
     *    - If needed                    *
     *************************************/
    FHE_Params params;
    FFT_Data PTD;
    Ring Rg;
    if (Share::SD.type == Full)
    {
        string key_file = "Data/FHE-Key-" + to_string(my_number) + ".key";
        inp.open(key_file);
        if (inp.fail())
        {
            throw file_error(key_file);
        }
        bigint p0, p1, pr;
        unsigned int hwt, N;
        inp >> N >> p0 >> p1 >> pr >> hwt;
        if (p != pr)
        {
            throw data_mismatch();
        }

        // Initialize data
        Rg.initialize(2 * N);
        PTD.init(Rg, gfp::get_ZpD());
        params.set(Rg, p0, p1, hwt, SD.n);
    }
    else
    { // Make dummy params to avoid having pk/sk as pointers
        Rg.initialize(8);
        params.set(Rg, 17, 17, 1, false);
    }

    /*************************************
     * Load FHE keys                     *
     *************************************/
    FHE_PK pk(params, p);
    FHE_SK sk(params, p);
    if (Share::SD.type == Full)
    {
        char ch;
        do
        {
            inp.get(ch);
        } while (ch != ':');
        inp >> pk >> sk;
        inp.close();
        stringstream public_key;
        public_key << pk;
        material_run.fhe_key_hash = Hash(public_key.str());
    }

    /* Initialize SSL */
    SSL_CTX *ctx;
    Init_SSL_CTX(ctx, my_number, SD);

    unsigned int number_FHE_threads = 0;
    if (Share::SD.type == Full && (SD.fake_offline == 0 || SD.fake_sacrifice == 0))
    {
        number_FHE_threads = fhefacts;
    }
    material_run.fhe_factories = number_FHE_threads;
    material_run.memory = memtype;

    // Here you configure the IO in the machine
    //  - This depends on what IO machinary you are using
    unique_ptr<Input_Output_Base> io;
    if (api_constructor)
    {
      
        // Here we expect you to supply a function that generates
        // the IO machinery object.
        io.reset(api_constructor(api_handle));
    }
    else
    {
        //  Here we are just using the simple IO class

        /// -*- DATABASES -*- ///
        //       auto ios= std::make_unique<Input_Output_DB>();
        //       ios->init(my_number,true);

        /// -*- FILESYSTEM -*- ///
        auto ios = std::make_unique<Input_Output_FS>();
        ios->init(true);

        io = std::move(ios);
    }

    /* Initialize the machine and run SCALE
     *  - Which one we use depends on whether we are using
     *    HSS or not
     */
    if (Share::SD.Etype == HSS)
    {
        Machine<aBitVector, aBit> machine;
        if (verbose < 0)
        {
            // Remember to reverse the sign here
            machine.set_verbose(-verbose);
            verbose = 0;
        }
        machine.SetUp_Memory(my_number, memtype);

        machine.Setup_IO(std::move(io));

        // Load the initial tapes for the first program into the schedule
        unsigned int no_online_threads = machine.schedule.Load_Programs(progname);

        Run_Scale(my_number, no_online_threads, PTD, pk, sk, MacK, ctx, portnum, SD, machine, OCD, number_FHE_threads,
                  OT_disable, verbose);
    }
    else
    {
        Machine<aBitVector2, Share2> machine;
        if (verbose < 0)
        {
            // Remember to reverse the sign here
            machine.set_verbose(-verbose);
            verbose = 0;
        }
        machine.SetUp_Memory(my_number, memtype);

        machine.Setup_IO(std::move(io));

        // Load the initial tapes for the first program into the schedule
        unsigned int no_online_threads = machine.schedule.Load_Programs(progname);

        Run_Scale(my_number, no_online_threads, PTD, pk, sk, MacK, ctx, portnum, SD, machine, OCD, number_FHE_threads,
                  OT_disable, verbose);
    }

    Destroy_SSL_CTX(ctx);

    printf("End of prog\n");
    fflush(stdout);
}
