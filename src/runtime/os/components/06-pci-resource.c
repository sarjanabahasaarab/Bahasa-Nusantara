#include "06-pci-resource.h"
#include <stdint.h>
int nus_pci_resource_valid(nus_pci_resource r){return r.size!=0u&&r.base<=UINT64_MAX-r.size&&r.is_io<=1u&&r.is_64bit<=1u&&!(r.is_io&&r.is_64bit);}
int nus_pci_resources_conflict(nus_pci_resource a,nus_pci_resource b){
 if(!nus_pci_resource_valid(a)||!nus_pci_resource_valid(b)||a.is_io!=b.is_io)return 0;
 return a.base<b.base+b.size&&b.base<a.base+a.size;
}
