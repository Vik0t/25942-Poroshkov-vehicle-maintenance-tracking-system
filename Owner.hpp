#pragma once

#include <string>

class Owner {
    int ownerId;
    public:
    std::string ownerName;
    std::string ownerAddress;
    std::string ownerPhone;
  

    Owner(int ownerId, const std::string& ownerName, const std::string& ownerAddress, const std::string& ownerPhone)
        : ownerId(ownerId), ownerName(ownerName), ownerAddress(ownerAddress), ownerPhone(ownerPhone) {}

    int getOwnerId() const { return ownerId; }
    std::string getOwnerName() const { return ownerName; }

    
};
