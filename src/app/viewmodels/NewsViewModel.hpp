#pragma once

#include <optional>

#include "src/app/repositories/Database.hpp"

struct NewsViewModel
{
private:
    NewsRepository &newsRepository = Database::instance().newsRepository;

    std::optional<NewsEntity> currentNews;

public:
    NewsViewModel()
    {
        loadNextNews();
    }

    bool loadNextNews()
    {
        currentNews = newsRepository.last();

        return currentNews.has_value();
    }

    bool hasNews() const
    {
        return currentNews.has_value();
    }

    const NewsEntity &getNews() const
    {
        return currentNews.value();
    }
};