#include "15-power-state.h"
int nus_power_transition_valid(nus_power_state a,nus_power_state b){
 if(a< NUS_POWER_RUNNING||a>NUS_POWER_HALTED||b<NUS_POWER_RUNNING||b>NUS_POWER_HALTED)return 0;
 switch(a){
 case NUS_POWER_RUNNING:return b==NUS_POWER_SUSPENDING||b==NUS_POWER_SHUTTING_DOWN;
 case NUS_POWER_SUSPENDING:return b==NUS_POWER_SUSPENDED||b==NUS_POWER_RUNNING;
 case NUS_POWER_SUSPENDED:return b==NUS_POWER_RESUMING;
 case NUS_POWER_RESUMING:return b==NUS_POWER_RUNNING||b==NUS_POWER_SHUTTING_DOWN;
 case NUS_POWER_SHUTTING_DOWN:return b==NUS_POWER_HALTED;
 case NUS_POWER_HALTED:return 0;
 }
 return 0;
}
