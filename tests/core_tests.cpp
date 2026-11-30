#include "evihcra/core.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <fstream>
#include <chrono>
using namespace evihcra;
void check(bool value, const char *message) {
    if (!value)
        throw std::runtime_error(message);
}
int main() {
    try {
        Bytes sample{'1', '2', '3', '4', '5', '6', '7', '8', '9'};
        check(crc32(sample) == 0xcbf43926, "CRC32の標準検証値");
        check(adler32(sample) == 0x091e01de, "Adler32の独立検証用データ");
        auto p = plan_deflate(4096, 0, 4096, true, false);
        check(p.packed_size == 717824, "基準となる最大ストリームサイズ");
        check(encode_deflate(Bytes(4096, 42), p).size() == 717824, "最大長");
        auto l = plan_lzma2(4096, 0, 4096, true, false);
        check(l.packed_size == 16385, "LZMA2の最大長");
        auto packed = encode_lzma2({0, 1, 255}, plan_lzma2(3, 0, 3, true, false));
        check(packed == Bytes({1, 0, 0, 0, 2, 0, 0, 1, 2, 0, 0, 255, 0}),
              "空でないLZMA2チャンクの構造");
        check(encode_lzma2({}, plan_lzma2(0, 0, 1, false, false)) == Bytes{0}, "空のLZMA2終端マーカー");
        const auto large = (1ull << 32) + 257;
        auto unlimited = plan_deflate(large, 0, 0, true, false);
        check(unlimited.blocks == large, "4 GiBを超えても既定のブロック数上限がないこと");
        check(unlimited.packed_size == (large * 1402 + 7) / 8, "64ビット範囲での最大サイズ計画");
        auto large_lzma = plan_lzma2(large, 0, 0, true, false);
        check(large_lzma.blocks == large && large_lzma.packed_size == 4 * large + 1,
              "LZMA2の大容量ファイル計画に入力上限がないこと");
        bool overflow = false;
        try {
            plan_deflate(std::numeric_limits<std::uint64_t>::max(), 0, 0, true, false);
        } catch (const Error &e) {
            overflow = e.key == "size_overflow";
        }
        check(overflow, "表現できないサイズをオーバーフローさせずにエラーにすること");
        std::atomic_bool cancel{true};
        bool stopped = false;
        try {
            encode_deflate(sample, plan_deflate(9, 30, 100, false, false), {&cancel, {}});
        } catch (const Error &e) {
            stopped = e.key == "cancelled";
        }
        check(stopped, "キャンセルによってエンコードが停止すること");
        auto directory =
            fs::temp_directory_path() /
            fs::path("evihcra-core-" +
                     std::to_string(
                         std::chrono::high_resolution_clock::now().time_since_epoch().count()));
        fs::create_directory(directory);
        struct Cleanup {
            fs::path path;
            ~Cleanup() {
                std::error_code error;
                fs::remove_all(path, error);
            }
        } cleanup{directory};
        auto source = directory / "source.bin";
        {
            std::ofstream file(source, std::ios::binary);
            std::string data(256 * 1024, 'x');
            file.write(data.data(), data.size());
        }
        Options options;
        options.inputs = {source};
        options.output = directory / "changed.zip";
        bool mutated = false, detected = false;
        Control changing{nullptr, [&](std::uint64_t, std::uint64_t) {
                             if (!mutated) {
                                 mutated = true;
                                 std::ofstream file(source, std::ios::binary | std::ios::app);
                                 file.put('y');
                             }
                         }};
        try {
            create_archive(options, changing);
        } catch (const Error &e) {
            detected = e.key == "source_changed";
        }
        check(mutated && detected && !fs::exists(options.output),
              "元ファイルの変更を検出した場合に途中のアーカイブを破棄すること");
        for (const auto &item : fs::directory_iterator(directory))
            check(item.path() == source, "元ファイルの変更による失敗時に一時ファイルが残らないこと");
        options.output = directory / "cancelled.zip";
        cancel = false;
        stopped = false;
        Control cancel_later{&cancel, [&](std::uint64_t, std::uint64_t) { cancel = true; }};
        try {
            create_archive(options, cancel_later);
        } catch (const Error &e) {
            stopped = e.key == "cancelled";
        }
        check(stopped && !fs::exists(options.output),
              "キャンセル時に書き込み途中のアーカイブを削除すること");
        for (const auto &item : fs::directory_iterator(directory))
            check(item.path() == source, "キャンセル時に一時ファイルが残らないこと");
        check(json_escape("a\n\"\\") == "a\\u000a\\\"\\\\", "JSONのエスケープ処理");
        std::cout << "コアの不変条件をすべて確認しました\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
