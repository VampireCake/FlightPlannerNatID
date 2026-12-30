#include "ShareCode.h"
#include "Format.h"
#include <cmath>

namespace
{
    const std::string cPrefix = "PLAN1-";       // broj je verzija zapisa
    // Znakovi koje nijedna aplikacija za poruke ne mijenja (Base64 za web adrese)
    const std::string cAlphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    constexpr int cFirstDay = 20089;            // 1.1.2025, da brojevi dana budu mali
    constexpr double cPositionScale = 10000;    // koordinate na 4 decimale
    constexpr size_t cMaxItems = 5000;

    // Zbir po kojem se prepoznaje pogresno prepisan ili odsjecen kod
    int checkSum(const std::string& bytes, size_t length)
    {
        int sum = 7;
        for (size_t i = 0; i < length; ++i)
            sum = (sum * 31 + static_cast<unsigned char>(bytes[i])) % 65536;
        return sum;
    }

    // Svaka 3 bajta (24 bita) postaju 4 znaka po 6 bita
    std::string toText(const std::string& bytes)
    {
        std::string text;
        int buffer = 0, nBits = 0;
        for (const char byte : bytes)
        {
            buffer = (buffer << 8) | static_cast<unsigned char>(byte);
            nBits += 8;
            while (nBits >= 6)
            {
                nBits -= 6;
                text += cAlphabet[(buffer >> nBits) & 63];
            }
            buffer &= 63;                       // ostaju samo jos neupisani biti
        }
        if (nBits > 0)
            text += cAlphabet[(buffer << (6 - nBits)) & 63];
        return text;
    }

    std::string toBytes(const std::string& text, size_t start)
    {
        std::string bytes;
        int buffer = 0, nBits = 0;
        for (size_t i = start; i < text.size(); ++i)
        {
            const size_t value = cAlphabet.find(text[i]);
            if (value == std::string::npos)
                break;                          // kraj koda, dalje je ostatak poruke
            buffer = ((buffer << 6) | static_cast<int>(value)) & 0xFFFF;
            nBits += 6;
            if (nBits >= 8)
            {
                nBits -= 8;
                bytes += static_cast<char>((buffer >> nBits) & 255);
            }
        }
        return bytes;
    }

    class Writer
    {
        std::string _bytes;
        std::vector<std::string> _texts;
    public:
        // Mali brojevi zauzimaju jedan bajt, veci dva ili vise. Najvisi bit znaci "ima jos".
        void number(long long value)
        {
            unsigned long long rest = value < 0 ? static_cast<unsigned long long>(-value) * 2 - 1
                                                : static_cast<unsigned long long>(value) * 2;
            while (rest > 127)
            {
                _bytes += static_cast<char>((rest & 127) | 128);
                rest >>= 7;
            }
            _bytes += static_cast<char>(rest);
        }

        // Tekst koji se ponavlja pise se samo prvi put, a kasnije njegov redni broj
        void text(const td::String& value)
        {
            const std::string str = value.c_str();
            for (size_t i = 0; i < _texts.size(); ++i)
                if (_texts[i] == str)
                    return number(static_cast<long long>(i) + 1);
            _texts.push_back(str);
            number(0);
            number(static_cast<long long>(str.size()));
            _bytes += str;
        }

        std::string finish()
        {
            const int sum = checkSum(_bytes, _bytes.size());
            _bytes += static_cast<char>(sum / 256);
            _bytes += static_cast<char>(sum % 256);
            return _bytes;
        }
    };

    // Cita istim redom kojim Writer pise. Poslije prve greske svi brojevi su 0, a isOk() vraca false.
    class Reader
    {
        const std::string& _bytes;
        size_t _length;
        size_t _pos = 0;
        bool _ok = true;
        std::vector<std::string> _texts;
    public:
        Reader(const std::string& bytes, size_t length) : _bytes(bytes), _length(length) {}
        bool isOk() const { return _ok; }

        long long number()
        {
            unsigned long long value = 0;
            for (int shift = 0; _ok && shift < 56; shift += 7)
            {
                if (_pos >= _length)
                    break;
                const unsigned char byte = static_cast<unsigned char>(_bytes[_pos++]);
                value |= static_cast<unsigned long long>(byte & 127) << shift;
                if (byte < 128)
                    return value % 2 == 0 ? static_cast<long long>(value / 2) : -static_cast<long long>(value / 2) - 1;
            }
            _ok = false;
            return 0;
        }

        // Broj koji mora biti u zadanom rasponu
        int number(int minValue, int maxValue)
        {
            const long long value = number();
            if (value < minValue || value > maxValue)
                _ok = false;
            return _ok ? static_cast<int>(value) : minValue;
        }

        td::String text()
        {
            const int index = number(0, static_cast<int>(_texts.size()));
            if (index > 0)
                return td::String(_texts[index - 1].c_str());
            const int length = number(0, static_cast<int>(_length - _pos));
            if (!_ok)
                return td::String();
            _texts.push_back(_bytes.substr(_pos, length));
            _pos += length;
            return td::String(_texts.back().c_str());
        }

        size_t count() { return static_cast<size_t>(number(0, static_cast<int>(cMaxItems))); }
    };

    // Redni broj zapisa s datim ID-em, 1 za prvi; 0 = nema ga
    template <typename T>
    int positionOf(const std::vector<T>& items, td::INT4 id)
    {
        for (size_t i = 0; i < items.size(); ++i)
            if (items[i].id == id)
                return static_cast<int>(i) + 1;
        return 0;
    }
}

std::string share::encode(const SharedPlan& plan)
{
    const PlanData& data = plan.data;
    Writer out;
    out.text(plan.name);
    out.number(data.cities.size());
    for (const City& city : data.cities)
    {
        out.text(city.name);
        out.text(city.country);
        out.number(city.nightPrice);
        out.number(city.hasPosition ? 1 : 0);
        if (city.hasPosition)
        {
            out.number(std::llround(city.lat * cPositionScale));
            out.number(std::llround(city.lon * cPositionScale));
        }
        out.text(city.note);
    }
    out.number(data.transports.size());
    for (const Transport& t : data.transports)
    {
        out.number(positionOf(data.cities, t.cityID));
        out.number(static_cast<int>(t.direction));
        out.number(static_cast<int>(t.kind));
        out.text(t.origin);
        out.text(t.destination);
        out.number(fmt::dayNumber(t.date) - cFirstDay);
        out.number(t.price);
        out.number(t.extra);
        out.text(t.note);
    }
    out.number(data.stays.size());
    for (const Stay& stay : data.stays)
    {
        out.number(positionOf(data.cities, stay.cityID));
        out.text(stay.name);
        out.number(stay.nightPrice);
        out.text(stay.note);
    }
    out.number(data.transfers.size());
    for (const Transfer& t : data.transfers)
    {
        out.number(positionOf(data.cities, t.cityID));
        out.number(positionOf(data.stays, t.stayID));
        out.number(static_cast<int>(t.use));
        out.number(static_cast<int>(t.kind));
        out.text(t.station);
        out.text(t.line);
        out.number(t.price);
        out.number(t.travelMinutes);
        out.number(t.waitMinutes);
        out.number(t.vehicles);
        out.text(t.note);
    }
    out.number(data.favorites.size());
    for (const Favorite& f : data.favorites)
    {
        out.number(positionOf(data.transports, f.outboundID));
        out.number(positionOf(data.transports, f.returnID));
        out.number(positionOf(data.stays, f.stayID));
    }
    return cPrefix + toText(out.finish());
}

bool share::decode(const std::string& message, SharedPlan& plan)
{
    const size_t start = message.find(cPrefix);
    if (start == std::string::npos)
        return false;
    const std::string bytes = toBytes(message, start + cPrefix.size());
    if (bytes.size() < 3)
        return false;
    const size_t length = bytes.size() - 2;
    const int sum = static_cast<unsigned char>(bytes[length]) * 256 + static_cast<unsigned char>(bytes[length + 1]);
    if (sum != checkSum(bytes, length))
        return false;

    Reader in(bytes, length);
    SharedPlan result;
    PlanData& data = result.data;
    result.name = in.text();
    const int maxMoney = static_cast<int>(cMaxAmount);
    for (size_t n = in.count(); n > 0 && in.isOk(); --n)
    {
        City city;
        city.id = static_cast<td::INT4>(data.cities.size()) + 1;
        city.name = in.text();
        city.country = in.text();
        city.nightPrice = in.number(0, maxMoney);
        city.hasPosition = in.number(0, 1) == 1;
        if (city.hasPosition)
        {
            city.lat = in.number(-900000, 900000) / cPositionScale;
            city.lon = in.number(-1800000, 1800000) / cPositionScale;
        }
        city.note = in.text();
        data.cities.push_back(city);
    }
    const int nCities = static_cast<int>(data.cities.size());
    for (size_t n = in.count(); n > 0 && in.isOk(); --n)
    {
        Transport t;
        t.id = static_cast<td::INT4>(data.transports.size()) + 1;
        t.cityID = in.number(1, nCities);
        t.direction = static_cast<Direction>(in.number(0, 1));
        t.kind = static_cast<TransportKind>(in.number(0, cTransportKinds - 1));
        t.origin = in.text();
        t.destination = in.text();
        t.date = td::Date(1970, 1, 1) + (in.number(-cFirstDay, 50000) + cFirstDay);
        t.price = in.number(0, maxMoney);
        t.extra = in.number(0, maxMoney);
        t.note = in.text();
        data.transports.push_back(t);
    }
    for (size_t n = in.count(); n > 0 && in.isOk(); --n)
    {
        Stay stay;
        stay.id = static_cast<td::INT4>(data.stays.size()) + 1;
        stay.cityID = in.number(1, nCities);
        stay.name = in.text();
        stay.nightPrice = in.number(0, maxMoney);
        stay.note = in.text();
        data.stays.push_back(stay);
    }
    const int nStays = static_cast<int>(data.stays.size());
    for (size_t n = in.count(); n > 0 && in.isOk(); --n)
    {
        Transfer t;
        t.id = static_cast<td::INT4>(data.transfers.size()) + 1;
        t.cityID = in.number(1, nCities);
        t.stayID = in.number(0, nStays);
        t.use = static_cast<TransferUse>(in.number(0, cTransferUses - 1));
        t.kind = static_cast<TransferKind>(in.number(0, cTransferKinds - 1));
        t.station = in.text();
        t.line = in.text();
        t.price = in.number(0, maxMoney);
        t.travelMinutes = in.number(0, 100000);
        t.waitMinutes = in.number(0, 100000);
        t.vehicles = in.number(0, 1000);
        t.note = in.text();
        data.transfers.push_back(t);
    }
    const int nTransports = static_cast<int>(data.transports.size());
    for (size_t n = in.count(); n > 0 && in.isOk(); --n)
    {
        Favorite f;
        f.outboundID = in.number(1, nTransports);
        f.returnID = in.number(1, nTransports);
        f.stayID = in.number(0, nStays);
        data.favorites.push_back(f);
    }
    if (!in.isOk())
        return false;
    plan = result;
    return true;
}
