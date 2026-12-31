#include "circuit.h"

string logicRam::get_lr_mode(){
    string result;
    switch(lr_mode){
        case SimpleDualPort:
            result = "SimpleDualPort";
            break;
        case ROM:
            result = "ROM";
            break;
        case SinglePort:
            result = "SinglePort";
            break;
        case TrueDualPort:
            result = "TrueDualPort";
            break;
    }
    return result;
}

void resource::pre_combination(){
    for (int poss_width = max_width; poss_width >= 1; poss_width /= 2){
        unsigned int poss_depth = pram_size/poss_width;
        pair<unsigned int, unsigned int> combination(poss_depth, poss_width);
        add_combination(combination);
    }
}

void construct_resource(vector<resource>& resource_list, operationType op, input_config input_pack){
        if(op == STRATIX_IV){
        //insert LUTRAM resource
        vector<pair<unsigned int, unsigned int>> comb;
        resource lut_resource = resource(LUTRAM, 2.0, 640, 640, 20, comb);
        //directly insert, since only two combination available
        pair<unsigned int, unsigned int> comb1(64, 10);
        pair<unsigned int, unsigned int> comb2(32, 20);
        lut_resource.add_combination(comb1);
        lut_resource.add_combination(comb2);
        resource_list.push_back(lut_resource);

        //insert 8192 BRAM
        comb.empty();
        resource bram8192_resource = resource(BRAM_8192, 10.0, 8192, 8192, 32, comb);
        bram8192_resource.pre_combination();
        resource_list.push_back(bram8192_resource);

        //insert 128k BRAM
        comb.empty();
        resource bram128k_resource = resource(BRAM_128K, 300.0, 131072, 131072, 128, comb);
        bram128k_resource.pre_combination();
        resource_list.push_back(bram128k_resource);
    }else if(op == NO_LUTRAM || op == WITH_LUTRAM){
        //insert the only type of BRAM according to the input
        vector<pair<unsigned int, unsigned int> > comb;
        unsigned int ratio = input_pack.get_bram_ratio()[0];
        unsigned int bram = input_pack.get_bram_size()[0];
        unsigned int m_width = input_pack.get_bram_mwidth()[0];
        resource bramcustom_resource = resource(BRAM_CUSTOM, ratio, bram, bram, m_width, comb);
        bramcustom_resource.pre_combination();
        resource_list.push_back(bramcustom_resource);
        if(op == WITH_LUTRAM){
            //insert LUTRAM resource
            vector<pair<unsigned int, unsigned int> > comb;
            resource lut_resource = resource(LUTRAM, input_pack.get_lutram_ratio(), 640, 640, 20, comb);
            //directly insert, since only two combination available
            pair<unsigned int, unsigned int> comb1(64, 10);
            pair<unsigned int, unsigned int> comb2(32, 20);
            lut_resource.add_combination(comb1);
            lut_resource.add_combination(comb2);
            resource_list.push_back(lut_resource);
        }
    }else if(op == MB_WITH_LUTRAM){
        //insert LUTRAM resource
        vector<pair<unsigned int, unsigned int> > comb;
        resource lut_resource = resource(LUTRAM,input_pack.get_lutram_ratio(), 640, 640, 20, comb);
        //directly insert, since only two combination available
        pair<unsigned int, unsigned int> comb1(64, 10);
        pair<unsigned int, unsigned int> comb2(32, 20);
        lut_resource.add_combination(comb1);
        lut_resource.add_combination(comb2);
        resource_list.push_back(lut_resource);

        comb.empty();
        resource bramcustom_resource = resource(BRAM_CUSTOM, input_pack.get_bram_ratio()[0],
                input_pack.get_bram_size()[0],input_pack.get_bram_size()[0],
                input_pack.get_bram_mwidth()[0], comb);
        bramcustom_resource.pre_combination();
        resource_list.push_back(bramcustom_resource);

        comb.empty();
        resource bramcustom2_resource = resource(BRAM_CUSTOM_2, input_pack.get_bram_ratio()[1],
                input_pack.get_bram_size()[1],input_pack.get_bram_size()[1],
                input_pack.get_bram_mwidth()[1], comb);
        bramcustom2_resource.pre_combination();
        resource_list.push_back(bramcustom2_resource);
    }
}

namespace {

// Limits and area constants, in minimum-width transistor areas. They match the course checker.
const unsigned int MAX_SERIES = 16;
const unsigned int LUTS_PER_LB = 10;
const double PLAIN_LB_AREA = 35000.0;
const double LUTRAM_LB_AREA = 40000.0;

typedef long long ll;

// One legal way to build a logical RAM from a physical RAM type
struct candidate{
    size_t type;            // index into resource_list
    unsigned int depth;     // configuration of each physical block
    unsigned int width;
    unsigned int serial;
    unsigned int parallel;
    unsigned int luts;      // decoder and multiplexer LUTs
    ll blocks;
};

// Resources used by a whole circuit
struct usage{
    ll logic_blocks;        // LBs of the original circuit
    ll luts;                // extra LUTs added by the mapping
    vector<ll> blocks;      // physical RAMs used, per resource_list entry

    void add(const candidate& c, int sign){
        luts += sign * (ll)c.luts;
        blocks[c.type] += sign * c.blocks;
    }
};

// LUTs needed for the decoder and output multiplexers of s blocks in series
unsigned int stacking_luts(unsigned int s, unsigned int width, bool true_dual_port){
    if(s <= 1) return 0;
    unsigned int mux_luts_per_bit = s <= 4 ? 1 : s <= 7 ? 2 : s <= 10 ? 3 : s <= 13 ? 4 : 5;
    unsigned int decoder_luts = (s == 2) ? 1 : s;
    unsigned int luts = mux_luts_per_bit * width + decoder_luts;
    return true_dual_port ? 2 * luts : luts;
}

vector<candidate> list_candidates(logicRam& ram, vector<resource>& resource_list){
    vector<candidate> result;
    bool tdp = ram.get_lr_mode_enum() == TrueDualPort;
    for(size_t t = 0; t < resource_list.size(); t++){
        resource& res = resource_list[t];
        if(tdp && res.get_pram_type() == LUTRAM) continue;     // LUTRAM cannot support TDP
        for(auto& dw: res.get_comb_list()){
            unsigned int depth = dw.first, width = dw.second;
            if(tdp && width == res.get_max_width()) continue;  // widest width is not available for TDP
            unsigned int s = (ram.get_lr_depth() + depth - 1) / depth;
            unsigned int p = (ram.get_lr_width() + width - 1) / width;
            if(s > MAX_SERIES) continue;
            candidate c = {t, depth, width, s, p, stacking_luts(s, ram.get_lr_width(), tdp), (ll)s * p};
            result.push_back(c);
        }
    }
    return result;
}

// Smallest chip, in LBs, that holds the circuit. The chip has one RAM of each type per `ratio` LBs
// (for LUTRAM: one LUTRAM-capable LB per `ratio` LBs), so any single resource can set its size.
ll required_lbs(const usage& u, const vector<ll>& ratios, const vector<bool>& is_lutram){
    ll logic = u.logic_blocks + (u.luts + LUTS_PER_LB - 1) / LUTS_PER_LB;
    ll required = 0;
    for(size_t t = 0; t < ratios.size(); t++){
        if(is_lutram[t]) logic += u.blocks[t];                 // a LUTRAM occupies a logic block
        required = max(required, u.blocks[t] * ratios[t]);
    }
    return max(required, logic);
}

double chip_area(ll lbs, vector<resource>& resource_list){
    double lb_area = PLAIN_LB_AREA;
    double bram_area = 0.0;
    for(auto& res: resource_list){
        if(res.get_pram_type() == LUTRAM){
            lb_area += (LUTRAM_LB_AREA - PLAIN_LB_AREA) / res.get_ratio();
        }else{
            double bits = res.get_pram_size();
            double one = 9000 + 5 * bits + 90 * ceil(sqrt(bits)) + 600 * 2 * (double)res.get_max_width();
            bram_area += (double)(lbs / (ll)res.get_ratio()) * one;
        }
    }
    return lbs * lb_area + bram_area;
}

} // namespace

// Maps every circuit in two steps: a greedy pass, then simulated annealing over the whole circuit.
// Chip area only grows with the number of LBs required, so both steps minimize that number.
void perform_basic_circuit_mapper(vector<circuit>& logic_circuit_list, vector<resource>& resource_list){
    vector<ll> ratios;
    vector<bool> is_lutram;
    for(auto& res: resource_list){
        ratios.push_back((ll)res.get_ratio());
        is_lutram.push_back(res.get_pram_type() == LUTRAM);
    }

    for(auto& circuit: logic_circuit_list){
        vector<logicRam>& rams = circuit.get_logic_ram_list();
        vector<vector<candidate>> options;
        vector<size_t> choice;
        usage used = {(ll)circuit.get_circuit_lb_num(), 0, vector<ll>(resource_list.size(), 0)};

        // Step 1: greedy. Take the option needing the fewest LBs given everything mapped so far.
        // Ties are common, so break them by the total share of the chip that is consumed.
        for(auto& ram: rams){
            options.push_back(list_candidates(ram, resource_list));
            vector<candidate>& opts = options.back();
            if(opts.empty()){
                cerr<<"Error: circuit "<<circuit.get_circuit_id()<<" RAM "<<ram.get_lr_id()
                    <<" cannot be mapped to this architecture"<<endl;
                exit(1);
            }
            size_t best = 0;
            ll best_lbs = 0;
            double best_share = 0.0;
            for(size_t k = 0; k < opts.size(); k++){
                used.add(opts[k], 1);
                ll lbs = required_lbs(used, ratios, is_lutram);
                used.add(opts[k], -1);
                double share = opts[k].luts / (double)LUTS_PER_LB + (double)(opts[k].blocks * ratios[opts[k].type]);
                if(k == 0 || lbs < best_lbs || (lbs == best_lbs && share < best_share)){
                    best = k;
                    best_lbs = lbs;
                    best_share = share;
                }
            }
            choice.push_back(best);
            used.add(opts[best], 1);
        }

        // Step 2: simulated annealing. Move one random RAM to a random option; accept worse moves
        // with a probability that falls as the temperature drops. The small second term gives a
        // direction when a move does not change the number of LBs required.
        auto cost = [&](const usage& u, ll lbs) -> double {
            double total = u.luts / (double)LUTS_PER_LB;
            for(size_t t = 0; t < ratios.size(); t++){
                total += (double)(u.blocks[t] * (is_lutram[t] ? 1 : ratios[t]));
            }
            return lbs + 0.02 * total;
        };
        ll best_lbs = required_lbs(used, ratios, is_lutram);
        vector<size_t> best_choice = choice;
        double current = cost(used, best_lbs);
        mt19937_64 rng(1);          // fixed seed: runs are repeatable
        const ll moves = rams.empty() ? 0 : max((ll)200000, 3000 * (ll)rams.size());
        const double t_start = max(1.0, best_lbs * 0.003), t_end = 0.05;
        double temperature = t_start;
        // Stop early once the RAMs add nothing to the size of the original circuit: that is optimal.
        for(ll i = 0; i < moves && best_lbs > used.logic_blocks; i++){
            if(i % 256 == 0) temperature = t_start * pow(t_end / t_start, (double)i / moves);
            size_t r = rng() % rams.size();
            size_t k = rng() % options[r].size();
            if(k == choice[r]) continue;
            used.add(options[r][choice[r]], -1);
            used.add(options[r][k], 1);
            ll lbs = required_lbs(used, ratios, is_lutram);
            double next = cost(used, lbs);
            if(next <= current || (rng() >> 11) * (1.0 / 9007199254740992.0) < exp((current - next) / temperature)){
                choice[r] = k;
                current = next;
                if(lbs < best_lbs){
                    best_lbs = lbs;
                    best_choice = choice;
                }
            }else{
                used.add(options[r][k], -1);
                used.add(options[r][choice[r]], 1);
            }
        }

        double area = chip_area(best_lbs, resource_list);
        vector<ll> totals(resource_list.size(), 0);
        for(size_t r = 0; r < rams.size(); r++){
            const candidate& c = options[r][best_choice[r]];
            totals[c.type] += c.blocks;
            circuit.add_mapped_ram(mappedRam(rams[r].get_lr_id(), (int)r, c.luts, c.serial, c.parallel,
                    resource_list[c.type].get_pram_type(), rams[r].get_lr_mode(),
                    rams[r].get_lr_depth(), rams[r].get_lr_width(), c.depth, c.width, area));
        }
        circuit.set_circuit_area(area);

        cout<<"circuit: "<<circuit.get_circuit_id()<<" LBs required: "<<best_lbs;
        for(size_t t = 0; t < totals.size(); t++){
            cout<<", "<<(is_lutram[t] ? string("LUTRAM") : to_string(resource_list[t].get_pram_size()) + "-bit BRAM")
                <<": "<<totals[t];
        }
        cout<<", area: "<<area<<endl;
    }
}
