#pragma once

#include "flp_data.hpp"

class FLP_Ads {
private:
    FLP_Data* data_;

public:
    explicit FLP_Ads(FLP_Data* data);
    FLP_Ads();
    ~FLP_Ads();
};
