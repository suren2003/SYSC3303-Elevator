#ifndef __FLOOR_SUB_SYSTEM_H__
#define __FLOOR_SUB_SYSTEM_H__

#include "../Misc.h"
#include "../Mailman/Mailman.h"

#define FILENAME "data.csv"
#define NUM_OF_FLOORS 22
#define FLOOR_PORT(floor) (BASE_FLOOR_PORT - 1 + (floor))

class FloorSubSystem
{
private:
    MessageBox& message_box; // pointer to the shared monitor
    void parseTime(const std::string& timeStr, int time[4]); // parse a string into 4 integer values representing time
public:
    FloorSubSystem( MessageBox& a_message_box ) : message_box(a_message_box) {} // constructor
    void operator()( const std::string& name, std::vector<message_t>& messages ); // operator function
    std::map<int, std::vector<message_t>> loadMessagesFromCSV(const std::string& filePath); // load meassages from a CSV and return of vector
};

#endif // #define __FLOOR_SUB_SYSTEM_H__