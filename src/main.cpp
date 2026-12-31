
#include "circuit.h"
#include <chrono>
#include <unordered_map>

void parse_input_file(vector<circuit>& logic_circuit_list);
void output_mapping_result(string output_file, vector<circuit>& logic_circuit_list, operationType op);
void output_my_area(string output_file, vector<circuit>& logic_circuit_list);

static void print_usage() {
    cout << "Usage:\n";
    cout << "  mapper 1\n";
    cout << "    Stratix IV baseline (no extra args).\n";
    cout << "\n";
    cout << "  mapper 2 <BRAM_SIZE> <MAX_WIDTH> <RATIO>\n";
    cout << "    No LUTRAM, single BRAM config.\n";
    cout << "    Example: mapper 2 8192 32 10\n";
    cout << "\n";
    cout << "  mapper 3 <BRAM_SIZE> <MAX_WIDTH> <RATIO> [LUTRAM_RATIO]\n";
    cout << "    With LUTRAM, single BRAM config. LUTRAM_RATIO defaults to 2.\n";
    cout << "    Example: mapper 3 8192 32 10\n";
    cout << "\n";
    cout << "  mapper 4 <LUTRAM_RATIO> <BRAM1_SIZE> <BRAM1_MAX_WIDTH> <BRAM1_RATIO> <BRAM2_SIZE> <BRAM2_MAX_WIDTH> <BRAM2_RATIO>\n";
    cout << "    Multi-bank with LUTRAM.\n";
    cout << "    Example: mapper 4 2 8192 32 10 131072 128 300\n";
    cout << "\n";
    cout << "RATIO: one BRAM per RATIO logic blocks. LUTRAM_RATIO: one LUTRAM-capable logic block per LUTRAM_RATIO.\n";
    cout << "Run from the repository root: inputs are read from data/, outputs are written to results/.\n";
}

int main(int argc, char **argv) {

    ios_base::sync_with_stdio(false);
    cin.tie(nullptr);

    if(argc < 2){
        cout<<"Cannot run: missing arguments."<<endl;
        print_usage();
        return 0;
    }

    auto t_start = std::chrono::steady_clock::now();

    vector<circuit> logic_circuit_list;
    //parse the input txt file, store all circuits info in the structure
    parse_input_file(logic_circuit_list);

    operationType my_op;
    int input_arg = atoi(argv[1]);
    string mapping_outname;
    vector<unsigned int> size_vec;
    vector<unsigned int> mwidth_vec;
    vector<unsigned int> bratio_vec;
    double lutram_ratio = 2.0; // one in two logic blocks supports LUTRAM
    vector<unsigned int> ratio_map;
    if(input_arg == 1){
        cout<<"Running program for structure: STRATIX-IV"<<endl;
        my_op = STRATIX_IV;
        mapping_outname = "mapping_STRATXIV.txt";
    }else if(input_arg == 2 || input_arg == 3){
        if(argc < 5){
            cout<<"Invalid arguments for mode 2/3."<<endl;
            print_usage();
            return 0;
        }

        size_vec.push_back(atoi(argv[2]));
        mwidth_vec.push_back(atoi(argv[3]));
        bratio_vec.push_back(atoi(argv[4]));
        if(input_arg == 2){
            cout<<"Running program for structure: NO LUTRAM with BRAM size: "<< size_vec[0]
                <<" with Max Width: "<<mwidth_vec[0]<<" with ratio: "<<bratio_vec[0]<<endl;
            my_op = NO_LUTRAM;
            mapping_outname = "mapping_NOLUTRAM_" + to_string(size_vec[0]) + "_" + to_string(mwidth_vec[0]) + "_" +
                              to_string(bratio_vec[0]) + ".txt";
        }else{
            cout<<"Running program for structure: WITH LUTRAM with BRAM size: "<< size_vec[0]
                <<" with Max Width: "<<mwidth_vec[0]<<" with ratio: "<<bratio_vec[0]<<endl;
            my_op = WITH_LUTRAM;
            mapping_outname = "mapping_WITHLUTRAM_" + to_string(size_vec[0]) + "_" + to_string(mwidth_vec[0]) + "_" +
                              to_string(bratio_vec[0]);
            if(argc > 5){
                lutram_ratio = atoi(argv[5]);
                mapping_outname += "_LUTRAM_" + to_string(int(lutram_ratio));
            }
            mapping_outname += ".txt";
        }
        cout<<"my output name would be "<<mapping_outname<<endl;
    }else if(input_arg == 4){
        if(argc < 9){
            cout<<"Invalid arguments for mode 4."<<endl;
            print_usage();
            return 0;
        }
        lutram_ratio = atoi(argv[2]);
        ratio_map.push_back(atoi(argv[2]));
        size_vec.push_back(atoi(argv[3]));
        mwidth_vec.push_back(atoi(argv[4]));
        bratio_vec.push_back(atoi(argv[5]));
        ratio_map.push_back(atoi(argv[5]));
        size_vec.push_back(atoi(argv[6]));
        mwidth_vec.push_back(atoi(argv[7]));
        bratio_vec.push_back(atoi(argv[8]));
        ratio_map.push_back(atoi(argv[8]));

        cout<<"Running program for structure: MB WITH LUTRAM with lutram support ratio: "<<lutram_ratio
        <<" BRAM size: "<< size_vec[0]<<" with Max Width: "<<mwidth_vec[0]<<" with ratio: "<<bratio_vec[0]
        <<" and BRAM size: "<< size_vec[1]<<" with Max Width: "<<mwidth_vec[1]<<" with ratio: "<<bratio_vec[1]<<endl;
        my_op = MB_WITH_LUTRAM;
        mapping_outname = "mapping_MBWITHLUTRAM_" + to_string(int(lutram_ratio))+"_"+
                to_string(size_vec[0]) + "_" + to_string(mwidth_vec[0]) + "_" +
                          to_string(bratio_vec[0]) + "_" + to_string(size_vec[1]) + "_" +
                          to_string(mwidth_vec[1]) + "_" + to_string(bratio_vec[1]) + ".txt";

    }
    else{
        cout<<"Cannot analyze the argument passed in."<<endl;
        print_usage();
        return 0;
    }

    bool valid = lutram_ratio >= 1;
    for(size_t i = 0; i < size_vec.size(); i++){
        valid = valid && (int)size_vec[i] > 0 && (int)mwidth_vec[i] > 0 && (int)bratio_vec[i] > 0
                && mwidth_vec[i] <= size_vec[i];
    }
    if(!valid){
        cerr<<"Error: sizes, widths and ratios must be positive integers, with width <= size."<<endl;
        return 1;
    }

    //prepare physical ram resource for the type of architecture that input specified
    vector<resource> arc_resource_list;
    construct_resource(arc_resource_list, my_op, input_config(size_vec, mwidth_vec, bratio_vec, lutram_ratio));

    //perform the actual mapping
    perform_basic_circuit_mapper(logic_circuit_list, arc_resource_list);

    //output the mapping file
    output_mapping_result("results/" + mapping_outname, logic_circuit_list, my_op);
    
    //also output per-circuit areas for geomean calculation
    output_my_area("results/area_" + mapping_outname, logic_circuit_list);

    auto t_end = std::chrono::steady_clock::now();
    double time_used = std::chrono::duration_cast<std::chrono::milliseconds>(t_end - t_start).count();
    cout<<"Runtime of the program: "<<time_used<<" ms"<<endl;

    return 0;
}

void parse_input_file(vector<circuit>& logic_circuit_list){
    string logic_rams_file = "data/logical_rams.txt";
    string logic_bc_file = "data/logic_block_count.txt";
    ifstream rams_fs(logic_rams_file);
    ifstream bc_fs(logic_bc_file);

    if(!rams_fs.is_open()){
        cerr<<"Error: cannot open "<<logic_rams_file<<endl;
        exit(1);
    }
    if(!bc_fs.is_open()){
        cerr<<"Error: cannot open "<<logic_bc_file<<endl;
        exit(1);
    }

    //get rid of the header line
    string header_line;
    getline(rams_fs, header_line);
    getline(rams_fs, header_line);
    getline(bc_fs, header_line);

    logic_circuit_list.reserve(100); // reserve space for typical benchmark sizes

    unsigned int bc_id, bc_num;
    while (bc_fs >> bc_id >> bc_num) {
        logic_circuit_list.emplace_back(bc_id, bc_num, vector<logicRam>(), vector<mappedRam>());
    }

    static const unordered_map<string, logicRamMode> mode_map = {
        {"SimpleDualPort", SimpleDualPort},
        {"ROM", ROM},
        {"SinglePort", SinglePort},
        {"TrueDualPort", TrueDualPort}
    };

    unsigned int circuit_number, lram_id, lram_d, lram_w;
    string lram_mode;
    while (rams_fs >> circuit_number >> lram_id >> lram_mode >> lram_d >> lram_w) {
        auto it = mode_map.find(lram_mode);
        logicRamMode actual_mode = (it != mode_map.end()) ? it->second : TrueDualPort;
        
        logic_circuit_list[circuit_number].add_logic_ram(logicRam(lram_id, actual_mode, lram_d, lram_w));
    }
}

void output_mapping_result(string output_file, vector<circuit>& logic_circuit_list, operationType op){
    ofstream outs;
    outs.open(output_file);
    if(!outs.is_open()){
        cerr<<"Error: cannot write "<<output_file<<" (run from the repository root)"<<endl;
        exit(1);
    }
    for(auto& circuit: logic_circuit_list){
        int circuit_id = circuit.get_circuit_id();
        for(auto& mapped: circuit.get_mapped_ram_list()){
            // map custom types to canonical BRAM types for printing only (no mutation)
            architectureType print_type = mapped.get_arc_type();
            if(op == NO_LUTRAM){
                print_type = LUTRAM; // the checker numbers types from 1, so the only BRAM is type 1
            }else if(print_type == BRAM_CUSTOM){
                print_type = BRAM_8192; // type 2
            }else if(print_type == BRAM_CUSTOM_2){
                print_type = BRAM_128K; // type 3
            }
            outs<<circuit_id<<" "<<mapped.get_ram_id()<<" "<<mapped.get_additional_lut()<<" LW "<<mapped.get_logic_width()<<" LD "
                <<mapped.get_logic_depth()<<" ID "<<mapped.get_mappedram_id()<<" S "<<mapped.get_serial()<<" P "<<mapped.get_parallel()
                <<" Type "<<print_type<<" Mode "<<mapped.get_lr_mode()<<" W "<<mapped.get_mapped_width()
                <<" D "<<mapped.get_mapped_depth()<<"\n";
        }
    }
    outs.close();
}

void output_my_area(string output_file, vector<circuit>& logic_circuit_list){
    ofstream outs;
    outs.open(output_file);
    if(!outs.is_open()){
        cerr<<"Error: cannot write "<<output_file<<" (run from the repository root)"<<endl;
        exit(1);
    }
    double log_sum = 0.0;
    for(auto& circuit: logic_circuit_list){
        int circuit_id = circuit.get_circuit_id();
        outs<<circuit_id<<" "<<circuit.get_circuit_area()<<"\n";
        log_sum += log(circuit.get_circuit_area());
    }
    outs.close();
    cout<<"Geometric Average Area: "<<exp(log_sum / logic_circuit_list.size())<<endl;
}


