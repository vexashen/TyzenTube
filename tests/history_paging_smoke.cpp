#include "yt/innertube.hpp"
#include <cassert>
int main()
{
    yt::FeedPage page;
    const auto nested = R"({"horizontalListRenderer":{"continuations":[{"nextContinuationData":{"continuation":"older"}}]}})";
    assert(yt::parse_feed_page(nested, &page) && page.continuation.empty());
    assert(yt::parse_feed_page(nested, &page, true) && page.continuation == "older");
    const auto grid = R"({"gridRenderer":{"continuations":[{},{"nextContinuationData":{"continuation":"second"}}]}})";
    assert(yt::parse_feed_page(grid, &page, true) && page.continuation == "second");
    const auto section = R"({"sectionListRenderer":{"continuations":[{"nextContinuationData":{"continuation":"outer"}}],"contents":[{"gridRenderer":{"continuations":[{"nextContinuationData":{"continuation":"inner"}}]}}]}})";
    assert(yt::parse_feed_page(section, &page, true) && page.continuation == "outer");
    assert(yt::parse_feed_page("{}", &page, true) && page.continuation.empty());
}
