#pragma once

#include <string>

class Owner {
    int ownerId;
    std::string ownerName;
    std::string ownerAddress;
    std::string ownerPhone;

public:
    Owner(int ownerId, const std::string& ownerName, const std::string& ownerAddress,
          const std::string& ownerPhone)
        : ownerId(ownerId), ownerName(ownerName), ownerAddress(ownerAddress), ownerPhone(ownerPhone) {}

    int getOwnerId() const { return ownerId; }
    const std::string& getOwnerName() const { return ownerName; }
    const std::string& getOwnerAddress() const { return ownerAddress; }
    const std::string& getOwnerPhone() const { return ownerPhone; }
};
