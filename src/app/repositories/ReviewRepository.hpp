#pragma once

#include <string>
#include <optional>
#include <vector>
#include <cstdint>

#include "src/app/repositories/FileStorage.hpp"
#include "src/data_structures/Dictionary.hpp"
#include "src/app/models/Date.hpp"

using std::optional;
using std::string;
using std::vector;

enum class ReviewState
{
    Approved, // 0
    ChangesRequested, // 1
    Commented // 2
};

struct ReviewEntity
{
    uint64_t id;
    uint64_t pullRequestId;
    uint64_t reviewerId;
    string comment;
    ReviewState state;
    Date publishDate;
};

// schema: ID - PULL_REQUEST_ID - REVIEWER_ID - COMMENT - STATE - DD - MM - YYYY
struct ReviewRepository
{
private:
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 8;

    static constexpr int ID_INDEX = 0;
    static constexpr int PULL_REQUEST_ID_INDEX = 1;
    static constexpr int REVIEWER_ID_INDEX = 2;
    static constexpr int COMMENT_INDEX = 3;
    static constexpr int STATE_INDEX = 4;
    static constexpr int DAY_INDEX = 5;
    static constexpr int MONTH_INDEX = 6;
    static constexpr int YEAR_INDEX = 7;

    const string filePath;

    Dictionary<uint64_t, ReviewEntity> reviewsById;
    Dictionary<uint64_t, vector<uint64_t>> pullRequestToReviewIds;

    void indexPullRequestReview(uint64_t pullRequestId, uint64_t reviewId)
    {
        if (pullRequestToReviewIds.contains(pullRequestId))
        {
            pullRequestToReviewIds[pullRequestId].push_back(reviewId);
        }
        else
        {
            pullRequestToReviewIds.add(pullRequestId, { reviewId });
        }
    }

    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            ReviewEntity review;

            review.id = static_cast<uint64_t>(std::stoull(row[ID_INDEX]));
            review.pullRequestId = static_cast<uint64_t>(std::stoull(row[PULL_REQUEST_ID_INDEX]));
            review.reviewerId = static_cast<uint64_t>(std::stoull(row[REVIEWER_ID_INDEX]));
            review.comment = row[COMMENT_INDEX];
            review.state = static_cast<ReviewState>(std::stoi(row[STATE_INDEX]));
            review.publishDate.day = std::stoi(row[DAY_INDEX]);
            review.publishDate.month = std::stoi(row[MONTH_INDEX]);
            review.publishDate.year = std::stoi(row[YEAR_INDEX]);

            reviewsById.add(review.id, review);

            indexPullRequestReview(review.pullRequestId, review.id);
        });
    }

public:
    ReviewRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    optional<ReviewEntity> findById(uint64_t id) const
    {
        return reviewsById.get(id);
    }

    vector<ReviewEntity> findByPullRequestId(uint64_t pullRequestId) const
    {
        vector<ReviewEntity> result;
        auto reviewIds = pullRequestToReviewIds.get(pullRequestId);

        if (!reviewIds)
        {
            return result;
        }

        for (uint64_t reviewId : *reviewIds)
        {
            auto review = reviewsById.get(reviewId);

            if (review)
            {
                result.push_back(*review);
            }
        }

        return result;
    }

    size_t count() const
    {
        return reviewsById.count();
    }
};