#pragma once
#include "atlas.h"

namespace atlas {
// The field switch and the ship drive are both visit-local.
struct Field {
  const char *name,*verb,*before,*after,*result,*note;
  Vec start;
  float pitch;
};
inline constexpr Field fields[]={
  {"MONSOON CROWN","WINCH BRIDGE","Left lift, then north to winch.","Cross east. Lift to the crown.",
   "Bridge extended / cross east","The trees have swallowed the cranes.",{15.5f,5,4.5f},.095f},
  {"NIGHT MANGROVE","LIGHT BEACON","West lift, then north to beacon.","Cross to shrine / east lift down.",
   "Tide bridge raised / shrine open","The lamps still answer the tide.",{15.5f,1,4.5f},.055f},
  {"HELIOGRAPH","ALIGN MIRRORS","West lift. Follow the gold line.","Cross the lens. East lift down.",
   "Iris aligned / solar walk open","Once a year the two suns overlap.",{15.5f,5,4.5f},.08f}
};
constexpr int FieldBase=7,FieldCount=sizeof(fields)/sizeof(*fields);
inline const Field& field(int wing){return fields[wing-FieldBase];}
}
