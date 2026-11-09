#include "gameplay/session.h"
#include <cstdio>
#include <cstdlib>
using namespace ramen;
static int checks;
static void require(bool ok) { ++checks; if(!ok) { std::fprintf(stderr,"reward-save check %d failed\n",checks); std::exit(1); } }
int main() {
 Session s;
 int rev=s.progress.revision;
 s.awardXp(1,5,false);
 require(s.progress.revision>rev && s.levels[0].xp==5);
 rev=s.progress.revision; s.awardXp(1,0,false); require(s.progress.revision==rev);
 s.cooking.completedBroth=kCustomerBroth; s.cooking.evaluation.overall=75;
 s.grantCookingRewards(1); const int firstXp=s.levels[0].xp;
 rev=s.progress.revision; s.cooking.completedBroth=kCustomerBroth; s.grantCookingRewards(1);
 require(s.progress.revision>rev && s.cooking.bowlsCooked==2 && s.levels[0].xp==firstXp);
 s.lastCookedBroth=0; s.lastCookedTare=0; s.customer.orderState=2;
 rev=s.progress.revision; s.serveCustomerBowl(1);
 require(s.progress.revision>rev && s.customer.served==1 && s.customer.orderState==2);
 Customer restored; require(loadCustomer(saveCustomer(s.customer),restored));
 require(restored.served==1 && restored.orderState==2);
 Cooking restoredCook; require(loadCooking(saveCooking(s.cooking),restoredCook));
 require(restoredCook.bowlsCooked==2 && restoredCook.bestScore==75);
 std::printf("%d reward-save checks passed\n",checks);
}
