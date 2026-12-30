//
//  TableEdit nad podacima iz memorije. Svaki red pamti ID zapisa koji prikazuje.
//
#pragma once
#include <gui/TableEdit.h>
#include <dp/IDatabase.h>
#include <vector>

class TextTable : public gui::TableEdit
{
public:
    struct Col
    {
        td::String title;
        td::INT2 width;
        bool alignRight = false;
        td::String toolTip = td::String();      // prazno = naslov kolone
    };
    struct Row
    {
        td::INT4 id;
        std::vector<td::String> cells;
    };
private:
    dp::IDataSetPtr _dataSet;
    std::vector<td::INT4> _ids;
    std::function<void(td::INT4)> _onSelected;
    bool _filling = false;
public:
    TextTable(const std::vector<Col>& cols)
    : _dataSet(dp::createConnectionlessDataSet(dp::IDataSet::Size::Medium))
    {
        dp::DSColumns dataCols(_dataSet->allocBindColumns(cols.size()));
        for (size_t i = 0; i < cols.size(); ++i)
        {
            td::String name;
            name.format("c%d", static_cast<int>(i));
            dataCols << name.c_str() << td::string8;
        }
        _dataSet->execute();

        gui::Columns visibleCols(allocBindColumns(cols.size()));
        for (size_t i = 0; i < cols.size(); ++i)
            visibleCols << gui::Header(static_cast<td::BYTE>(i), cols[i].title, cols[i].toolTip.isEmpty() ? cols[i].title : cols[i].toolTip, cols[i].width,
                                       cols[i].alignRight ? td::HAlignment::Right : td::HAlignment::Left);
        init(_dataSet);

        onChangedSelection([this](td::INT4 row)
        {
            if (!_filling && _onSelected && row >= 0 && row < static_cast<td::INT4>(_ids.size()))
                _onSelected(_ids[row]);
        });
        // Klik na vec oznacen red ne mijenja izbor, zato dvoklik uvijek otvara zapis
        onActivate([this](td::INT4 row)
        {
            if (_onSelected && row >= 0 && row < static_cast<td::INT4>(_ids.size()))
                _onSelected(_ids[row]);
        });
    }

    // Poziva se kad korisnik izabere red ili dvaput klikne na njega
    void onSelectedID(const std::function<void(td::INT4)>& fn) { _onSelected = fn; }

    void fill(const std::vector<Row>& rows)
    {
        _filling = true;
        clean();
        _ids.clear();
        beginUpdate();
        for (const auto& row : rows)
        {
            auto& cells = getEmptyRow();
            // Vlastita kopija: natID broji najvise 15 dijeljenja istog teksta
            for (size_t i = 0; i < getNumberOfColumns(); ++i)
                cells[i].setValue(i < row.cells.size() ? td::String(row.cells[i].c_str()) : td::String());
            push_back();
            _ids.push_back(row.id);
        }
        endUpdate();
        if (!rows.empty())
            selectRow(0, false);
        _filling = false;
    }

    void selectID(td::INT4 id)
    {
        for (size_t i = 0; i < _ids.size(); ++i)
            if (_ids[i] == id)
            {
                if (getFirstSelectedRow() == static_cast<int>(i))
                    return;
                _filling = true;
                selectRow(static_cast<int>(i), false);
                _filling = false;
                return;
            }
    }
};
