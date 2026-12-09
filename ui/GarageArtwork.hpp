#pragma once

#include <QString>

struct GarageArtwork {
    QString resource;
    QString caption;
};

GarageArtwork artworkFor(const QString& make, const QString& model);
