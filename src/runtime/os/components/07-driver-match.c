#include "07-driver-match.h"
int nus_driver_id_matches(nus_driver_id s,nus_pci_identity d){
 if(s.match_class>1u)return 0;
 if(s.match_class)return s.class_code==d.class_code&&s.subclass==d.subclass;
 return s.vendor==d.vendor&&s.device==d.device;
}
