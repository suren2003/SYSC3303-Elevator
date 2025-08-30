#ifndef __GUI_SUB_SYSTEM_H__
#define __GUI_SUB_SYSTEM_H__

#include "../Misc.h"

class GuiSubSystem
{
private:
    MessageBox& message_box; // pointer to the shared monitor
    int terminatesReceived;
public:
    GuiSubSystem( MessageBox& a_message_box ) : message_box(a_message_box), terminatesReceived(0) {} // constructor
    void operator()( const std::string& name ); // suedo main function within the class
};

#endif // #define __GUI_SUB_SYSTEM_H__