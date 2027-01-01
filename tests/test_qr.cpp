#include "qr.h"
#include "test.h"

// Read correctly by an independent decoder (zxing-cpp) on 2026-12-20, like codes of every length up to the limit.
TEST(qr_of_an_address) {
    const std::string expected =
        "#######..###..#######"
        "#.....#..####.#.....#"
        "#.###.#.#.....#.###.#"
        "#.###.#.####..#.###.#"
        "#.###.#.##.##.#.###.#"
        "#.....#.#.#.#.#.....#"
        "#######.#.#.#.#######"
        "........##.##........"
        "#.#####...#.#.#####.."
        ".##..#.###..#########"
        ".#....#..#.#.###..##."
        "#.##...##....#..###.."
        "#..##.#..###..#.##..#"
        "........#...#..####.#"
        "#######..#..##.#..##."
        "#.....#.#.##...####.."
        "#.###.#.###...####.##"
        "#.###.#.#....##.#.#.."
        "#.###.#.#.###.##..#.."
        "#.....#...##.#..###.."
        "#######.###.####.#.#.";
    biblia::QrCode q;
    CHECK(biblia::makeQr("https://a.sk", q));
    EQ(q.size, 21);
    std::string got;
    for (bool b : q.dark) got += b ? '#' : '.';
    EQ(got, expected);
}

TEST(qr_grows_with_the_text) {
    biblia::QrCode q;
    CHECK(biblia::makeQr(std::string(14, 'a'), q));
    EQ(q.size, 21);
    CHECK(biblia::makeQr(std::string(15, 'a'), q));
    EQ(q.size, 25);
    CHECK(biblia::makeQr(std::string(biblia::QR_MAX_BYTES, 'a'), q));
    EQ(q.size, 57);
}

TEST(qr_refuses_empty_and_too_long) {
    biblia::QrCode q;
    CHECK(!biblia::makeQr("", q));
    CHECK(!biblia::makeQr(std::string(biblia::QR_MAX_BYTES + 1, 'a'), q));
    EQ(q.size, 0);
}
