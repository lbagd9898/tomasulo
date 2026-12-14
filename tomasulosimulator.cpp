#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <assert.h>
#include <limits>

using std::cout;
using std::endl;
using std::string;
using std::vector;
using namespace std;

string inputtracename = "trace.txt";
// remove the ".txt" and add ".out.txt" to the end as output name
string outputtracename = inputtracename.substr(0, inputtracename.length() - 4) + ".out.txt";
string hardwareconfigname = "config.txt";

enum Operation
{
	ADD,
	SUB,
	MULT,
	DIV,
	LOAD,
	STORE
};
// The execute cycle of each operation: ADD, SUB, MULT, DIV, LOAD, STORE
const int OperationCycle[6] = {2, 2, 10, 40, 2, 2};

struct HardwareConfig
{
	int LoadRSsize;	 // number of load reservation stations
	int StoreRSsize; // number of store reservation stations
	int AddRSsize;	 // number of add reservation stations
	int MultRSsize;	 // number of multiply reservation stations
	int FRegSize;	 // number of fp registers
};

// We use the following structure to record the time of each instruction
struct InstructionStatus
{
	int cycleIssued;
	int cycleExecuted; // execution completed
	int cycleWriteResult;
};

// Register Result Status structure
struct RegisterResultStatus
{
	string ReservationStationName;
	bool dataReady;
};

/*********************************** ↓↓↓ Todo: Implement by you ↓↓↓ ******************************************/
struct Instruction {
	int num = 0;
	string op;
	string dest;
	string src1;
	string src2;
	int issue = -1;
};

class RegisterResultStatuses
{
public:
	RegisterResultStatuses(int FRegSize) {
		for (int i=0; i<FRegSize; i++) {
			RegisterResultStatus RRS;
			RRS.ReservationStationName = "";
			RRS.dataReady = false;
			_registers.push_back(RRS);
		}
	}

/*********************************** ↑↑↑ Todo: Implement by you ↑↑↑ ******************************************/
	/*
	Print all register result status. It is called by PrintRegisterResultStatus4Grade() for grading.
	If you don't want to write such a class, then make sure you call the same function and print the register
	result status in the same format.
	*/
	string _printRegisterResultStatus() const
	{
		std::ostringstream result;
		for (int idx = 0; idx < _registers.size(); idx++)
		{
			result << "F" + std::to_string(idx) << ": ";
			result << _registers[idx].ReservationStationName << ", ";
			result << "dataRdy: " << (_registers[idx].dataReady ? "Y" : "N") << ", ";
			result << "\n";
		}
		return result.str();
	}
/*********************************** ↓↓↓ Todo: Implement by you ↓↓↓ ******************************************/
pair<string, string> checkSrcRegs(string &src1, string &src2) {
	string tag1 = getTag(src1);
	string tag2 = getTag(src2);
	return {tag1, tag2};
}

string getTag(string &src) {
	if (src[0] != 'F') {
		return "";
	}
	int idx = stoi(src.substr(1));
	const RegisterResultStatus &r = _registers[idx];
	if (r.ReservationStationName.empty() || r.dataReady) {
		return "";
	}
	return r.ReservationStationName;
}

void occupyRRS(string &dest, string &rsName) {
	int idx = stoi(dest.substr(1));
	_registers[idx].ReservationStationName = rsName;
	_registers[idx].dataReady = false;
}

void broadcast(const string& tag) { 
	for(RegisterResultStatus& result : _registers) {
		if(result.ReservationStationName == tag){
			result.dataReady = true;
		}
	}
}
private:
	vector<RegisterResultStatus> _registers;
};

// Define your Reservation Station structure
struct ReservationStation
{
	string name;
	Operation op;
	bool busy = false;
	string vj;
	string vk;
	string qj;
	string qk;
	int remainCycle = 0;
	int index = -1;
	int finishCycle = 0; 
};

int i = -1;
int cycle = 0;
class ReservationStations
{
public:
	ReservationStations(const HardwareConfig& hardwareConfig) {
		for (int i = 0; i < hardwareConfig.LoadRSsize; i++) {
			ReservationStation station;
			station.name = "Load" + to_string(i);
			station.op = LOAD;
			_stations.push_back(station);
			}
		for (int i = 0; i < hardwareConfig.StoreRSsize; i++) {
			ReservationStation station;
			station.name = "Store" + to_string(i);
			station.op = STORE;
			_stations.push_back(station);
			}
		for (int i = 0; i < hardwareConfig.AddRSsize; i++) {
			ReservationStation station;
			station.name = "Add" + to_string(i);
			station.op = ADD;
			_stations.push_back(station);
			}
		for (int i = 0; i < hardwareConfig.MultRSsize; i++) {
			ReservationStation station;
			station.op = MULT;
			station.name = "Mult" + to_string(i);
			_stations.push_back(station);
			}
		}

	pair<string, int> selectForBroadcast() {
		vector <ReservationStation*> cycles0;
		for (ReservationStation& rs : _stations) {
			if (rs.remainCycle == 0) {
				cycles0.push_back(&rs);
			}
		}
		int idx = -1;
		ReservationStation* chosen = nullptr;
		for (ReservationStation* rs : cycles0) {
			if (chosen == nullptr || rs->index > idx) {
				chosen = rs;
				idx = rs->index;
			}
		}
		if (chosen == nullptr) {
			return {"", -1};
		};
		string name = chosen->name;
		reset(idx);
		return {name, idx};
	}

	void decrementCyclesIfReady(int thisCycle, vector<InstructionStatus>& inststatus) {
		for (ReservationStation& rs : _stations) {
			if (rs.busy == 1 && rs.qj == "" && rs.qk == "" && rs.remainCycle > 0) {
				rs.remainCycle--;
				if (rs.remainCycle == 0) {
					rs.finishCycle = thisCycle;
					inststatus[rs.index].cycleExecuted = thisCycle;
				}
			}
		}
	}
	void reset(int i) {
		string stationName = _stations[i].name;
		_stations[i] = ReservationStation();
		_stations[i].name = stationName;
	}

	void compareTag(const string& tag) {
		for(ReservationStation& station : _stations) {
			if (!station.busy) { 
				continue; 
			}
			if(station.qk == tag) {
				station.vk = tag;
				station.qk = "";
			}
			if(station.qj == tag) {
				station.vj = tag;
				station.qj = "";
			}
		}
	}

	void freeStation(string& tag) {
		for (ReservationStation& rs : _stations) {
			if (rs.name == tag) {
				rs.busy = false;
				rs.index = -1;
				rs.remainCycle = 0;
				rs.finishCycle = 0;
				rs.vj = rs.vk = rs.qj = rs.qk = "";
				return;
			}
		}
	}
	bool anyBusy() {
		for (ReservationStation& rs : _stations) {
			if (rs.busy == true) {
				return true;
			}		
		}
		return false;
	}

	int cycleCount(Operation op) {
		switch (op) {
			case MULT: return 10;
			case DIV: return 40;
			default: return 2;
		}
	}
	string checkifFree(Instruction &inst) {
		Operation op = opText(inst.op);
		Operation group = groupedOpText(inst.op);
		for (ReservationStation& rs : _stations) {
			if (!rs.busy && rs.op == group) {
				return rs.name;
			}
		}
		return "";
	}

	void insert(string& rsName, Instruction &inst, string &src1, string &src2) {
		for (ReservationStation& rs : _stations) {
			if (rs.name != rsName) {
				continue;
			}
			rs.busy = true;
			rs.index = inst.num;
			rs.remainCycle = cycleCount(opText(inst.op));
			rs.finishCycle = 0;

			rs.qj = src1;
			rs.qk = src2;
			rs.vj = src1.empty() ? inst.src1 : "";
			rs.vk = src2.empty() ? inst.src2 : "";
			return;
		}
	}


private:
	vector<ReservationStation> _stations;

};

class CommonDataBus
{
public:
	void clearBus() {
		_tag = "";
		_instIndex = -1;
	}

	void searchVal(const string& tag, int i) {
		assert(!valid());
		_tag = tag; 
		_instIndex = i;
	}

	bool valid() const {
		return _instIndex != -1;
	}
	
	const string& tag() const {
		return _tag; 
	}

	int index() const {
		return _instIndex;
	}

private: 
	string _tag = "";
	int _instIndex = -1;
};

// Function to simulate the Tomasulo algorithm
void simulateTomasulo(RegisterResultStatuses& RRSs, 
	vector<Instruction>& instructions, 
	ReservationStations& resStations, 
	vector <InstructionStatus>& instructionStatus
	)
{

	int thiscycle = 1; // start cycle: 1
	int inst = 0;
	CommonDataBus cdb;
	
	while (thiscycle < 100000000)
	{
		// cdb.clearBus();
		// Reservation Stations should be updated every cycle, and broadcast to Common Data Bus
		resStations.decrementCyclesIfReady(thiscycle, instructionStatus);
		//hold these for cbd
		auto [newTag, newIdx] = resStations.selectForBroadcast();
		
		//broadcast the old results of cdb
		if (cdb.valid()) {
			string tag = cdb.tag();
			int idx = cdb.index();
			RRSs.broadcast(tag);
			resStations.compareTag(tag);
			resStations.freeStation(tag);
			instructionStatus[idx].cycleWriteResult = thiscycle;
			cdb.clearBus();
		}

		if (newTag != "") {
			cdb.searchVal(newTag, newIdx);
		}

		//	to-do next
		// Issue new instruction in each cycle as long as we don't run out
		if (inst < instructions.size()) {
			Instruction& currInst = instructions[inst];
			string resName = resStations.checkifFree(currInst);
			//if no station is open, continue without incrementing
			if (resName == "") {
				continue;
			};
			pair<string, string> tags = RRSs.checkSrcRegs(currInst.src1, currInst.src2);
			resStations.insert(resName, currInst, tags.first, tags.second);
			if (currInst.op != "LOAD") {
				RRSs.occupyRRS(resName, currInst.dest);
			}
			instructionStatus[inst].cycleIssued = thiscycle;	
		}
	
		// At the end of this cycle, we need this function to print all registers status for grading

		//uncomment
		// PrintRegisterResultStatus4Grade(outputtracename, registerResultStatus, thiscycle);
		
		if (inst >= instructions.size() && !resStations.anyBusy() && !cdb.valid()) {
			break;
		}
		++thiscycle;
		++inst;
		// The simulator should stop when all instructions are finished.
		// ...
	}
};

/*********************************** ↑↑↑ Todo: Implement by you ↑↑↑ ******************************************/

/*
print the instruction status, the reservation stations and the register result status
@param filename: output file name
@param instructionStatus: instruction status
*/
void PrintResult4Grade(const string &filename, const vector<InstructionStatus> &instructionStatus)
{
	std::ofstream outfile(filename, std::ios_base::app); // append result to the end of file
	outfile << "Instruction Status:\n";
	for (int idx = 0; idx < instructionStatus.size(); idx++)
	{
		outfile << "Instr" << idx << ": ";
		outfile << "Issued: " << instructionStatus[idx].cycleIssued << ", ";
		outfile << "Completed: " << instructionStatus[idx].cycleExecuted << ", ";
		outfile << "Write Result: " << instructionStatus[idx].cycleWriteResult << ", ";
		outfile << "\n";
	}
	outfile.close();
}

/*
print the register result status each 5 cycles
@param filename: output file name
@param registerResultStatus: register result status
@param thiscycle: current cycle
*/
void PrintRegisterResultStatus4Grade(const string &filename,
									 const RegisterResultStatuses &registerResultStatus,
									 const int thiscycle)
{
	if (thiscycle % 5 != 0)
		return;
	std::ofstream outfile(filename, std::ios_base::app); // append result to the end of file
	outfile << "Cycle " << thiscycle << ":\n";
	outfile << registerResultStatus._printRegisterResultStatus() << "\n";
	outfile.close();
}

Operation opText(const string &name) {
	if (name == "ADD") return ADD;
	if (name == "SUB") return SUB;
	if (name == "MULT") return MULT;
	if (name == "DIV") return DIV;
	if (name == "LOAD") return LOAD;
	if (name == "STORE") return STORE;
	assert(false);
	return ADD;
};

Operation groupedOpText(const string &name) {
	if (name == "ADD" || name == "SUB") return ADD;
	if (name == "MULT" || name == "DIV") return MULT;
	if (name == "LOAD") return LOAD;
	if (name == "STORE") return STORE;
	assert(false);
	return ADD;
}

int main(int argc, char **argv)
{
	if (argc > 1)
	{
		hardwareconfigname = argv[1];
		inputtracename = argv[2];
	}

	HardwareConfig hardwareConfig;
	std::ifstream config;
	config.open(hardwareconfigname);
	config >> hardwareConfig.LoadRSsize;  // number of load reservation stations
	config >> hardwareConfig.StoreRSsize; // number of store reservation stations
	config >> hardwareConfig.AddRSsize;	  // number of add reservation stations
	config >> hardwareConfig.MultRSsize;  // number of multiply reservation stations
	config >> hardwareConfig.FRegSize;	  // number of fp registers
	config.close();

/*********************************** ↓↓↓ Todo: Implement by you ↓↓↓ ******************************************/

	// Read instructions from a file (replace 'instructions.txt' with your file name)
	vector <Instruction> instructions;
	ifstream file("trace.txt");
	if (!file) {
		return 1;
	}
	string line;
	int i = 0;
	while (getline(file, line)) {
		if (line.empty()) continue;
		std::istringstream ss(line);
		Instruction inst;
		inst.num = i;
		ss >> inst.op >> inst.dest >> inst.src1 >> inst.src2;
		instructions.push_back(inst);
		i++;
	}

	for (const auto& in : instructions)
    std::cout << in.num << ": " << in.op << " " << in.dest << " "
              << in.src1 << " " << in.src2 << " issue=" << in.issue << "\n";




	// initialize res-stations and RRS
	ReservationStations resStations(hardwareConfig);
	RegisterResultStatuses RRSs(hardwareConfig.FRegSize);

	// Initialize the instruction status table
	InstructionStatus init = {0, 0, 0};
	vector<InstructionStatus> instructionStatus(instructions.size(), init);

	// Simulate Tomasulo:
	simulateTomasulo(RRSs, instructions, resStations, instructionStatus);

/*********************************** ↑↑↑ Todo: Implement by you ↑↑↑ ******************************************/

	// At the end of the program, print Instruction Status Table for grading
	//uncomment
	// PrintResult4Grade(outputtracename, instructionStatus);

	return 0;
}
