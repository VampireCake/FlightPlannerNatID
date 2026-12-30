//
//  Plan zapisan kao kratak tekst koji se moze poslati porukom, npr. "PLAN1-AbC...".
//
#pragma once
#include "Model.h"
#include <string>

struct SharedPlan
{
    td::String name;
    PlanData data;          // ID-evi su redni brojevi: 1, 2, 3...
};

namespace share
{
    std::string encode(const SharedPlan& plan);
    // Kod moze biti i usred poruke. Vraca false ako ga nema ili je ostecen.
    bool decode(const std::string& message, SharedPlan& plan);
}
