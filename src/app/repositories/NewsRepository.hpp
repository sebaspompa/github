#pragma once

#include <string>
#include <optional>
#include <cstdint>

#include "src/app/repositories/FileStorage.hpp"
#include "src/data_structures/Dictionary.hpp"
#include "src/app/models/Date.hpp"

using std::optional;
using std::string;

struct NewsEntity
{
    uint64_t id;
    string title;
    string content;
    string category;
    Date publishDate;
};

// schema: ID - TITLE - CONTENT - CATEGORY - DD - MM - YYYY
struct NewsRepository
{
private:
    // Config
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 7;

    static constexpr int ID_INDEX = 0;
    static constexpr int TITLE_INDEX = 1;
    static constexpr int CONTENT_INDEX = 2;
    static constexpr int CATEGORY_INDEX = 3;
    static constexpr int DAY_INDEX = 4;
    static constexpr int MONTH_INDEX = 5;
    static constexpr int YEAR_INDEX = 6;

    const string filePath;

    // DB principal indexado por id de la noticia
    Dictionary<uint64_t, NewsEntity> newsById;

private:
    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            NewsEntity news;

            news.id = static_cast<uint64_t>(std::stoull(row[ID_INDEX]));
            news.title = row[TITLE_INDEX];
            news.content = row[CONTENT_INDEX];
            news.category = row[CATEGORY_INDEX];
            news.publishDate.day = std::stoi(row[DAY_INDEX]);
            news.publishDate.month = std::stoi(row[MONTH_INDEX]);
            news.publishDate.year = std::stoi(row[YEAR_INDEX]);

            newsById.add(news.id, news);
        });
    }

public:
    NewsRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    optional<NewsEntity> findById(uint64_t id) const
    {
        return newsById.get(id);
    }

    size_t count() const
    {
        return newsById.count();
    }
};