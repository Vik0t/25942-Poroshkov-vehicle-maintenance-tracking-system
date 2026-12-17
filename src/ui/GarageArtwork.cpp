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


const Artwork catalogue[]{
    {"Toyota", {"тойота", "тоёта"}, "Crown", {"краун"}, "crown"},
    {"Toyota", {"тойота", "тоёта"}, "Camry", {"камри"}, "camry"},
    {"Honda", {"хонда"}, "Civic", {"сивик", "цивик"}, "civic"},
    {"Honda", {"хонда"}, "Accord", {"аккорд", "аккорда"}, "sentra"},
    {"Kia", {"киа"}, "Rio", {"рио"}, "rio"},
    {"Renault", {"рено"}, "Logan", {"логан"}, "logan"},
    {"Volkswagen", {"фольксваген", "vw"}, "Golf", {"гольф"}, "golf"},
    {"BMW", {"бмв"}, "M3 GTR", {"M3GTR", "M3 E46 GTR", "М3 ГТР"}, "m3-gtr"},
    {"BMW", {"бмв"}, "330Ci", {"330 ci"}, "m3-gtr"},
    {"Nissan", {"ниссан"}, "240SX", {"240 SX"}, "240sx"},
    {"Nissan", {"ниссан"}, "Silvia", {"сильвия", "сильвиа"}, "240sx"},
    {"Nissan", {"ниссан"}, "Sentra SE-R Spec V", {"Sentra", "сентра"}, "sentra"},
    {"Mazda", {"мазда"}, "RX-7", {"rx7", "рх-7"}, "mazda"},
    {"Lexus", {"лексус"}, "IS 300", {"is300"}, "lexus"},
    {"Ford", {"форд"}, "Focus ZX3", {"Focus", "фокус"}, "ford"},
    {"Audi", {"ауди"}, "A3", {"а3"}, "a3"},
    {"Audi", {"ауди"}, "S4", {"с4"}, "a3"},
    {"Subaru", {"субару"}, "Impreza", {"импреза"}, "subaru"},
    {"Peugeot", {"пежо"}, "206", {"206 GTi"}, "206-gti"},
    {"Lada", {"лада", "ваз", "vaz"}, "2114", {"самара-2", "samara-2"}, "206-gti"},
    {"Škoda", {"skoda", "шкода"}, "Octavia", {"октавия"}, "skoda"},
    {"Hyundai", {"хендай", "хёндэ", "хундай"}, "Tiburon", {"тибурон", "coupe"}, "hyundai"},
    {"Acura", {"акура"}, "RSX", {"рсх"}, "rsx"},
    {"Chevrolet", {"шевроле"}, "Cobalt", {"кобальт"}, "rsx"}
};

bool startsWithName(const QString& text, const QString& name) {
    return text.compare(name, Qt::CaseInsensitive) == 0 || text.startsWith(name + ' ', Qt::CaseInsensitive);
}

QString resourceFor(const Artwork& art) {
    return ":/garage/cars/" + art.file + ".webp";
}
}

QString artworkFor(const QString& make, const QString& model) {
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
            if (startsWithName(name, alias)) {
                return resourceFor(art);
            }
        }
    }
    return representative ? resourceFor(*representative) : QStringLiteral(":/garage/cars/generic.webp");
}
