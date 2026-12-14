// Source: https://usaco.guide/general/io

#include <bits/stdc++.h>
using namespace std;

// special structs
struct kvcache_meta {
    string ID;
    unsigned int P; // prompt tokens
    unsigned int g; // generated tokens
    unsigned int M; // max generated tokens

    // default constructor
    kvcache_meta() : ID(""), P(0), g(0), M(0) {}

    // parametisized constructor
    kvcache_meta(string id, unsigned int n, unsigned int i, unsigned int j) : 
    ID(id), P(n), g(i), M(j) {}
};

struct latency_data {
    string ID;
    unsigned int arrival; // STEP where request arrived to the queue
    unsigned int ttft; // delta from arrival,STEP of admission
    unsigned int e2e; // delta from arrival,STEP of finish
    bool admitted; // check if it has arrived (to not double-arrive after a preemption)

    // default constructor
    latency_data() : arrival(0), ttft(0), e2e(0), admitted(false) {}

    // parametisized constructor
    latency_data(unsigned int step0, unsigned int step1, unsigned int step2, bool preempt) : 
    arrival(step0), ttft(step1), e2e(step2), admitted(preempt) {}
};

// GLOBAL
unordered_map<string, short> idstatus; // 0 = unknown | 1 = waiting | 2 = rejected | 3 = running | 4 = finished 
deque<kvcache_meta> requeue; // queue of requests, formatted {ID, P, g, M}
unordered_map<string, latency_data> latency_meta; // latency data, formatted {ID, {arrival, ttft, e2e, admitted}}
unsigned int blocks; // number of blocks
unsigned int block_size; // size of each block
unsigned int free_space; // simulation of the KVcache's memory blocks, blocks-(used_blocks)
unsigned int max_batch = INT_MAX; // max requests allowed in kvc_dec
unsigned int max_tokens = INT_MAX; // max tokens 
unsigned int steps = 0; // number of steps passed
bool paged = false; // pagd mode boolean
unsigned int preemptions = 0; // preemption global counter for paged mode

// func protos
void INIT();
void ADD(const string id, const unsigned int P, const unsigned int M);
void STEP(vector<kvcache_meta>& kvc_dec, vector<string>& kvcache);
void STATUS(const vector<kvcache_meta>& kvc_dec);
void FREE_BLOCKS();
void LIMITS();
void LATENCY();
void MODE();
void PREEMPTIONS();
void ADD_SHARED();
void CACHE_HITS();

// main control
int main() {
    ios_base::sync_with_stdio(0); cin.tie(0);
    // INIT() is guaranteed to always come first
    string inst; cin >> inst;
    if (inst == "INIT") {
        INIT();
    }

    // KV cache mock initialization
    vector<kvcache_meta> kvc_dec; // KVcache request processing metadata, formatted {ID, P, g, M}
    vector<string> kvcache(blocks, "");// KV cache memory blocks representation (true == used)
    free_space = blocks; // o(1) lookup for FREE_BLOCKS()

    // argument/instruction running loop
    while (cin >> inst) {
        if (inst == "ADD") {
            // argument initialization
            string id; cin >> id; // ID
            unsigned int P; cin >> P; // prompt tokens
            unsigned int M; cin >> M; // generated tokens
            ADD(id, P, M);
        } else if (inst == "STEP") {
            steps++;
            STEP(kvc_dec, kvcache);
        } else if (inst == "STATUS") {
            STATUS(kvc_dec);
        } else if (inst == "FREE_BLOCKS") {
            FREE_BLOCKS();
        } else if (inst == "LIMITS") {
            LIMITS();
        } else if (inst == "LATENCY") {
            LATENCY();
        } else if (inst == "MODE") {
            MODE();
        } else if (inst == "PREEMPTIONS") {
            PREEMPTIONS();
        } 
        
        else {
            cerr << "input_file: UNKNOWN INSTRUCTION - FATAL ERROR\n";
            return 1;
        }
    }

    return 0;
}

// instruction functions defs
// init KV cache
void INIT() {   
    // initialize KVcache block arguments from provided
    cin >> blocks;
    cin >> block_size;

    // print confirmation
    cout << "ok\n";
    return;
}

// add request to the queue
void ADD(const string id, const unsigned int P, const unsigned int M) {
    // reject IDs already used
    if (idstatus[id] != 0) {
        cout << "false\n";
        return;
    }

    else {
        // calculate request token size
        unsigned int n;
        if (paged == false) {
            n = P+M; // non-paged mode reserves all the blocks the request is gonna need in it's timeline
        } else if (paged == true) {
            n = P+1;  // paged mode only reserves prompt + first token and grows linerly on-the-go
        }

        // reject requests that don't fit in memory
        const unsigned int size = (n + block_size - 1) / block_size;
        if (size > blocks) {
            cout << "rejected\n";
            idstatus[id] = 2; // set as rejected
            return;
        }
        
        // queue the request
        requeue.push_back({id, P, 0, M});
        latency_meta[id] = {steps, 0, 0, false}; // time to arrival
        cout << "queued\n";
        // set ID as waiting in queue
        idstatus[id] = 1;
    }
    return;
}

// run a GPU pass on it's decode-admit-finish cycle
void STEP(vector<kvcache_meta>& kvc_dec, vector<string>& kvcache) {
    // decode; every request inside the KVcache generates one token in parallel
    unsigned int gen = 0; // total tokens generated this step (global counter)
    unsigned int admission = 0;
    for (size_t i = 0; i < kvc_dec.size(); i++) {
        auto &x = kvc_dec[i];
        // non-paged mode generates one token and doesn't do any more checks
        if (paged == false) {
            x.g++; 
            gen++;
            continue;
        } 

        // paged-mode decoding checks blocks availability first before generating next token
        else if (paged == true) {
            // check if a new block is needed
            const unsigned int n = x.P + x.g;
            const unsigned int size = (n + block_size - 1) / block_size;
            const unsigned int new_size = ((n+1) + block_size - 1) / block_size;
            cerr << new_size << ' ' << size << '\n';

            // note: this is sketchy but valid since only 1 token is generated per decode, per step
            if (new_size > size) {
                // check if there are free blocks and assign
                bool assign = false;    
                for (auto&k:kvcache) {
                    if (k == "") {
                        k = x.ID;
                        free_space--;
                        assign = true; 
                        break;
                    }
                }
                if (assign == true) {
                    x.g++; 
                    gen++;
                }
                // if there weren't free blocks, activate preemption protocol (put last element back to queue)
                else if (assign == false) {
                    // free blocks
                    string idp = kvc_dec.back().ID; // last admitted request ID
                    bool self_preemption = (x.ID == idp) ? true : false;
                    for (auto&k:kvcache) {
                        if (k == idp) {
                            k = "";
                            free_space++;
                        }
                    }
                    // erase generated tokens and move to the front of the requeue, and mark as waiting
                    kvc_dec.back().g = 0;
                    requeue.push_front(move(kvc_dec.back()));
                    kvc_dec.pop_back(); // erase the element
                    idstatus[requeue.front().ID] = 1; // change status to waiting
                    preemptions++;
                    // safe against undefined behaviour
                    if (self_preemption) {
                        break;
                    }
                
                    // preempted blocks don't generate tokens in this step
                    // now assign
                    for (auto&k:kvcache) {
                        if (k == "") {
                            k = x.ID;
                            free_space--;
                            break;
                        }
                    }
                    // generate next token in the newly liberated-assigned block
                    gen++;
                    x.g++;
                }
            } 
            // preemption not necessary; raise normally
            else {
                x.g++; 
                gen++;
            }
        }
    }

    // admit; get elements out of the waiting queue and put them inside the cache while they fit
    while (!requeue.empty()) {
        // calculate how many blocks will the request in front take
        unsigned int n;
        if (paged == false) { // non-paged mode assigns all lifetime blocks
            n = requeue.front().P + requeue.front().M;
        } else if (paged == true) { // paged mode only needs prompt + first token
            n = requeue.front().P + 1;
        }

        const unsigned int size = (n + block_size - 1) / block_size;
        // check if there are enough blocks for it to fit
        if (size > free_space) {
            break; // don't take more requests this step; out of memory
        }

        // stop admissions if max_tokens or max_batch are gonna be surpassed
        if (!(admission + requeue.front().P <= max_tokens && kvc_dec.size() + 1 <= max_batch)) {
            break;
        }

        // update the free_blocks number, admit to the cache, and delete from queue
        kvc_dec.push_back(move(requeue.front()));
        {
            unsigned int assigned = 0;
            for (unsigned int i = 0; i < blocks; i++) {
                // assign the request in free blocks
                if (kvcache[i] == "" && assigned != size) {
                    assigned++;
                    kvcache[i] = kvc_dec.back().ID; 
                }
            }
        }
        idstatus[kvc_dec.back().ID] = 3; // mark request as running

        // update TTFT latency data (admitted being true means it's a preempted req)
        if (latency_meta[kvc_dec.back().ID].admitted == false) {
            unsigned int arrival = latency_meta[kvc_dec.back().ID].arrival;
            unsigned int TTFT = steps-arrival; // step of admission - step of arrival = TTFT delta
            latency_meta[kvc_dec.back().ID].ttft = TTFT;
            latency_meta[kvc_dec.back().ID].admitted = true;
        }

        requeue.pop_front(); // erase the moved shell
        free_space -= size;
        kvc_dec.back().g++; // generate the first token of the request
        gen++; admission += kvc_dec.back().P; // add first token and update prompt limits
    }
    cout << gen << ' '; // print generated tokens first

    // finish; pop all IDs that g == M and mark them as finished
    queue<string> finished; // save finished requests here
    // 1st, first scan for finished requests
    for (size_t i = 0; i < kvc_dec.size(); i++) {
        auto& x = kvc_dec[i];
        if (x.g == x.M) {
            idstatus[x.ID] = 4; // mark as finished

            // update E2E latency data
            unsigned int arrival = latency_meta[x.ID].arrival;
            unsigned int E2E = steps-arrival; // step of admission - step of arrival = E2E delta
            latency_meta[x.ID].e2e = E2E;

            finished.push(x.ID); // add to the ID list to erase
        }
    }

    // DEBUG SECTION -----------------------------------------------------------------------
    cerr << "STEP STATUS\n";
    for (auto&x:kvc_dec) {
        // print status of each
        cerr << "ID = " << x.ID << ' ' << x.g << ' ' << x.M << '\n';
    }
    // DEBUG SECTION -----------------------------------------------------------------------

    // if there were no finished elements (print -)
    if (finished.empty()) {
        cout << "-";
    }

    // if there were finished requests:
    // 2nd, erase them physically from memory and reset memory blocks to free
    else if (!finished.empty()) {
        while (!finished.empty()) {
            string x = finished.front();
            // erase it from kvc_dec to keep memory metadata at bay
            for (size_t i = 0; i < kvc_dec.size();) {
                if (kvc_dec[i].ID == x) {
                    // erase-remove lambda function, massive optimization from before (o(n*k) -> o(n^2))
                    kvc_dec.erase(
                        remove_if(kvc_dec.begin(), kvc_dec.end(), [](const kvcache_meta& del) {
                            return del.g >= del.M; // move all finished elements past a new start pointer
                        }),
                        kvc_dec.end()
                    );
                }
                else {
                    i++;
                }
            }

            // reset kvcache memory used by finished blocks to free
            for (auto&k:kvcache) {
                if (k == x) {
                    free_space++;
                    k =  ""; 
                }
            }

            // print finished elements one by one
            cout << x; 
            finished.pop(); // pop finished element
            // separate elements per commas while there still are
            if (!finished.empty()) {
                cout << ", ";
            }
        }
    }
    cout << '\n';
    return;
}

// check current status of a request
void STATUS(const vector<kvcache_meta>& kvc_dec) {
    /* 
        glosary:
        0 = unknown | 1 = waiting | 2 = rejected | 3 = running | 4 = finished
    */

    // check idstatus
    string id; cin >> id;
    // state machine
    unsigned int state = idstatus[id];
    if (state == 0) { 
        cout << "unknown\n";
    } else if (state == 1) {
        cout << "waiting\n";
    } else if (state == 2) {
        cout << "rejected\n";
    } else if (state == 3) {
        // get the current g value
        unsigned int g = 0;
        for (auto&x:kvc_dec) {
            if (x.ID == id) {
                g = x.g;
            }
        }
        cout << "running " << g << '\n';
    } else if (state == 4) {
        cout << "finished\n";
    }
    return;
}

// output number of free blocks
void FREE_BLOCKS() {
    // print free_space meta variable
    cout << free_space << '\n';
}

// set prompt tokens and admission limits
void LIMITS() {
    // set batch limits
    cin >> max_batch >> max_tokens;
    cout << "ok\n";
}

// print TTFT and E2E latency info
void LATENCY() {
    // 0 = unknown | 1 = waiting | 2 = rejected | 3 = running | 4 = finished 
    // running only has TTFT, finished has TTFT and E2E available. waiting has none
    string id; cin >> id; 
    if (idstatus[id] == 0) {
        cout << "unknown\n";
        return;
    } else if (idstatus[id] == 1) {
        cout << "- -\n";
        return;
    } else if (idstatus[id] == 2) {
        cout << "rejected\n";
        return;
    } else if (idstatus[id] == 3) {
        unsigned int TTFT = latency_meta[id].ttft;
        cout << TTFT << " -\n";
        return;
    } else if (idstatus[id] == 4) {
        unsigned int TTFT = latency_meta[id].ttft;
        unsigned int E2E = latency_meta[id].e2e;
        cout << TTFT << ' ' << E2E << '\n';
        return;
    }
    return;
}

// activate paged mode
void MODE() {
    string mode; cin >> mode;
    if (mode == "paged") {
        paged = true;
    }
    cout << "ok\n";
    return;
}

// print preemptions made so far
void PREEMPTIONS() {
    cout << preemptions << '\n';
    return;
}