#include "GarageArtwork.hpp"

#include <QStringList>

namespace {
struct Artwork {
    QString make;
    QStringList makeAliases;
    QString model;
    QStringList modelAliases;
    QString file;
};

// The first car for each make is also its illustration for other models.
const Artwork catalogue[]{
    {"Toyota", {"тойота", "тоёта"}, "Crown", {"краун"}, "crown"},
    {"Toyota", {"тойота", "тоёта"}, "Camry", {"камри"}, "camry"},
    {"Honda", {"хонда"}, "Civic", {"сивик", "цивик"}, "civic"},
    {"Honda", {"хонда"}, "Accord", {"аккорд", "аккорда"}, "accord"},
    {"Kia", {"киа"}, "Rio", {"рио"}, "rio"},
    {"Renault", {"рено"}, "Logan", {"логан"}, "logan"},
    {"Volkswagen", {"фольксваген", "vw"}, "Golf", {"гольф"}, "golf"},
    {"BMW", {"бмв"}, "330Ci", {"330 ci"}, "bmw"},
    {"Nissan", {"ниссан"}, "Silvia", {"сильвия", "сильвиа"}, "nissan"},
    {"Mazda", {"мазда"}, "RX-7", {"rx7", "рх-7"}, "mazda"},
    {"Lexus", {"лексус"}, "IS 300", {"is300"}, "lexus"},
    {"Ford", {"форд"}, "Focus", {"фокус"}, "ford"},
    {"Audi", {"ауди"}, "S4", {"с4"}, "audi"},
    {"Subaru", {"субару"}, "Impreza", {"импреза"}, "subaru"},
    {"Lada", {"лада", "ваз", "vaz"}, "2114", {"самара-2", "samara-2"}, "lada"},
    {"Škoda", {"skoda", "шкода"}, "Octavia", {"октавия"}, "skoda"},
    {"Hyundai", {"хендай", "хёндэ", "хундай"}, "Tiburon", {"тибурон", "coupe"}, "hyundai"},
    {"Chevrolet", {"шевроле"}, "Cobalt", {"кобальт"}, "chevrolet"}
};

bool startsWithName(const QString& text, const QString& name) {
    return text.compare(name, Qt::CaseInsensitive) == 0 || text.startsWith(name + ' ', Qt::CaseInsensitive);
}

QString resourceFor(const Artwork& art) {
    return ":/garage/cars/" + art.file + ".webp";
}
}

GarageArtwork artworkFor(const QString& make, const QString& model) {
    const QString brand = make.simplified();
    if (brand.isEmpty() && model.trimmed().isEmpty()) return {};

    const Artwork* representative = nullptr;
    for (const Artwork& art : catalogue) {
        if (art.make.compare(brand, Qt::CaseInsensitive) != 0 && !art.makeAliases.contains(brand, Qt::CaseInsensitive))
            continue;
        if (!representative) representative = &art;

        QString name = model.simplified();
        for (const QString& prefix : art.makeAliases + QStringList{art.make}) {
            if (name.startsWith(prefix + ' ', Qt::CaseInsensitive)) {
                name = name.mid(prefix.size() + 1);
                break;
            }
        }
        for (const QString& alias : art.modelAliases + QStringList{art.model}) {
            if (startsWithName(name, alias)) return {resourceFor(art), {}};
        }
    }
    if (!representative) return {":/garage/cars/generic.webp", "Концепт тюнинга"};
    return {resourceFor(*representative), "В гараже · " + representative->make + " " + representative->model};
}
