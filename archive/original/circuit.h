#ifndef LAB3_IMPLEMENTATION_CIRCUIT_H
#define LAB3_IMPLEMENTATION_CIRCUIT_H

#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iostream>
#include <tuple>
#include <utility>
#include <float.h>
#include <ctime>
#include <cmath>
#include <algorithm>

using namespace std;

enum logicRamMode {SimpleDualPort = 1, SinglePort, TrueDualPort, ROM};

enum architectureType {LUTRAM = 1, BRAM_8192, BRAM_128K, BRAM_CUSTOM, BRAM_CUSTOM_2};

enum operationType{STRATIX_IV = 1, NO_LUTRAM, WITH_LUTRAM, MB_WITH_LUTRAM};

//  how you pass BRAM/LUTRAM config into the mapper
class input_config{
private:
    vector<unsigned int> bram_size;
    vector<unsigned int> bram_mwidth;
    vector<unsigned int> bram_ratio;
    double lutram_ratio;
public:
    input_config(vector<unsigned int> bsize, vector<unsigned int> bmwidth,
                 vector<unsigned int> bratio, double lratio)
        : bram_size(bsize), bram_mwidth(bmwidth), bram_ratio(bratio), lutram_ratio(lratio) {}

    vector<unsigned int> get_bram_size() { return bram_size; }
    vector<unsigned int> get_bram_mwidth() { return bram_mwidth; }
    vector<unsigned int> get_bram_ratio() { return bram_ratio; }
    double get_lutram_ratio() { return lutram_ratio; }
};

// mapped RAM structure
class mappedRam{
private:
    unsigned int ram_id;
    int mappedram_id;
    unsigned int additional_lut;
    unsigned int serial;
    unsigned int parallel;
    architectureType arc_type;
    string lr_mode;
    unsigned int logic_depth;
    unsigned int logic_width;
    unsigned int mapped_depth;
    unsigned int mapped_width;
    double cost;

public:
    mappedRam(unsigned int rid, int mid, unsigned int alut, unsigned int ser,
              unsigned int par, architectureType atype, string lrmod,
              unsigned int ldepth, unsigned int lwidth,
              unsigned int mdepth, unsigned int w, double c)
        : ram_id(rid), mappedram_id(mid), additional_lut(alut), serial(ser),
          parallel(par), arc_type(atype), lr_mode(lrmod),
          logic_depth(ldepth), logic_width(lwidth),
          mapped_depth(mdepth), mapped_width(w), cost(c) {}
    
    void change_type(architectureType atype) { arc_type = atype; }
    int get_ram_id() { return ram_id; }
    int get_mappedram_id() { return mappedram_id; }
    unsigned int get_additional_lut() { return additional_lut; }
    unsigned int get_serial() { return serial; }
    unsigned int get_parallel() { return parallel; }
    architectureType get_arc_type() { return arc_type; }
    string get_lr_mode() { return lr_mode; }
    unsigned int get_logic_depth() { return logic_depth; }
    unsigned int get_logic_width() { return logic_width; }
    unsigned int get_mapped_depth() { return mapped_depth; }
    unsigned int get_mapped_width() { return mapped_width; }
    double get_cost() { return cost; }
};

// logic RAM structure
class logicRam{
private:
    unsigned int ram_id;
    logicRamMode lr_mode;
    unsigned int depth;
    unsigned int width;

public:
    logicRam(unsigned int id, logicRamMode mode, unsigned int d, unsigned int w)
        : ram_id(id), lr_mode(mode), depth(d), width(w) {}

    unsigned int get_lr_id() { return ram_id; }
    logicRamMode get_lr_mode_enum() { return lr_mode; }
    string get_lr_mode();
    unsigned int get_lr_depth() { return depth; }
    unsigned int get_lr_width() { return width; }
};

// circuit structure
class circuit{
private:
    unsigned int circuit_id;
    unsigned int lb_num;
    vector<logicRam> logic_ram_list;
    vector<mappedRam> mapped_ram_list;
    double test_area; //

public:
   circuit(unsigned int id, unsigned int lb_count, vector<logicRam> lr_list,vector<mappedRam> mr_list)
       : circuit_id(id), lb_num(lb_count), logic_ram_list(lr_list), mapped_ram_list(mr_list), test_area(0.0) {}

    void add_logic_ram(logicRam lr) { logic_ram_list.push_back(lr); }

    void add_mapped_ram(mappedRam mr) { mapped_ram_list.push_back(mr); }

    void set_circuit_area(double area) { test_area = area; }
    unsigned int get_circuit_id() { return circuit_id; }
    unsigned int get_circuit_lb_num() { return lb_num; }
    vector<logicRam>& get_logic_ram_list() { return logic_ram_list; }
    vector<mappedRam>& get_mapped_ram_list() { return mapped_ram_list; }
    double get_circuit_area() { return test_area; }
};

// architecture resource structure
class resource{
private:
    architectureType pram_type;
    double ratio;
    unsigned int pram_size;
    unsigned int max_depth;
    unsigned int max_width;
    vector<pair<unsigned int, unsigned int> > possible_comb_list;

public:
    resource(architectureType ptype, double r, unsigned int psize,
             unsigned int mdepth, unsigned int mwidth,
             vector<pair<unsigned int, unsigned int> > pclist)
        : pram_type(ptype), ratio(r), pram_size(psize),
          max_depth(mdepth), max_width(mwidth),
          possible_comb_list(pclist) {}
    
    void add_combination(pair<unsigned int, unsigned int> comb) {
        possible_comb_list.push_back(comb);
    }
    void pre_combination();
    architectureType get_pram_type() { return pram_type; }
    double get_ratio() { return ratio; }
    unsigned int get_pram_size() { return pram_size; }
    unsigned int get_max_depth() { return max_depth; }
    unsigned int get_max_width() { return max_width; }
    vector<pair<unsigned int, unsigned int> > get_comb_list() { return possible_comb_list; }
};

extern vector<circuit> logic_circuit_list;

extern vector<resource> arch_resource_list;

void construct_resource(vector<resource>& resource_list, operationType op, input_config input_pack);

void perform_basic_circuit_mapper(vector<circuit>& logic_circuit_list, vector<resource>& resource_list);

void perform_advanced_core_mapper(vector<circuit>& logic_circuit_list, vector<resource>& resource_list, operationType op,
        vector<unsigned int>ratio_list);

#endif //LAB3_IMPLEMENTATION_CIRCUIT_H

