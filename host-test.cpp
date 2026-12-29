#include "Stadia/host.h"
#include <cassert>
int main(){
 HostGate g;
 assert(!g.update(false,0));assert(!g.update(false,50000));
 assert(g.update(true,51000));assert(g.update(true,3000000));
 assert(g.update(false,3000001));assert(g.update(false,3010000));
 assert(g.update(true,3010001));assert(g.update(false,3020000));
 assert(!g.update(false,3030000));assert(!g.update(false,3050000));
 assert(g.update(true,3051000));assert(g.update(false,0xfffffff0u));
 assert(g.update(false,9983));assert(!g.update(false,9984));assert(g.update(true,10000));
}
