/**
 * @file example.cpp
 * @brief Example usage of the subyte library
 */

#include <iostream>
#include "subyte/subyte.hpp"

int main() {
    std::cout << "subyte example" << std::endl;

    using namespace subyte;

#define sb subyte

        auto show = [](const char* name, std::uint8_t raw, std::float16_t h) {
        std::cout << name
            << " raw=" << unsigned(raw)
            << " fp16_as_f32=" << static_cast<float>(h)
            << "\n";
        };

    auto dump = [&](const char* type_name, auto make_value, int i) {
        int v = std::pow(2,i);
        for (std::uint8_t r = 0; r < v; ++r) {
            auto v = make_value(r);
            std::string name = std::string(type_name) + " ";
            show(name.c_str(), v.raw_bits(), static_cast<std::float16_t>(v));
        }
        std::cout << "\n";
        };

    dump("ufp1 (S0E0M1 ieee)", [](std::uint8_t r) { return sb::subyte_t<0, 0, 1, sb::type_enum::ieee>{ r }; }, 1);
    dump("uint1 (S0E1M0 ieee)", [](std::uint8_t r) { return sb::subyte_t<0, 1, 0, sb::type_enum::ieee>{ r }; }, 1);
    dump("int1 (S1E0M0 ieee)", [](std::uint8_t r) { return sb::subyte_t<1, 0, 0, sb::type_enum::ieee>{ r }; }, 1);

    dump("ufp1 (S0E0M1 ocp_fp)", [](std::uint8_t r) { return sb::subyte_t<0, 0, 1, sb::type_enum::ocp_fp>{ r }; }, 1);

    dump("ufp1 (S0E0M1 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<0, 0, 1, sb::type_enum::ocp_mx>{ r }; }, 1);
    dump("uint1 (S0E1M0 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<0, 1, 0, sb::type_enum::ocp_mx>{ r }; }, 1);
    dump("int1 (S1E0M0 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<1, 0, 0, sb::type_enum::ocp_mx>{ r }; }, 1);

    dump("ufp1 (S0E0M1 fnuz)", [](std::uint8_t r) { return sb::subyte_t<0, 0, 1, sb::type_enum::fnuz>{ r }; }, 1);
    dump("int1 (S1E0M0 fnuz)", [](std::uint8_t r) { return sb::subyte_t<1, 0, 0, sb::type_enum::fnuz>{ r }; }, 1);

    dump("ufp2 (S0E0M2 ieee)", [](std::uint8_t r) { return sb::subyte_t<0, 0, 2, sb::type_enum::ieee>{ r }; }, 2);
    dump("ufp2 (S0E1M1 ieee)", [](std::uint8_t r) { return sb::subyte_t<0, 1, 1, sb::type_enum::ieee>{ r }; }, 2);
    dump("uint2 (S0E2M0 ieee)", [](std::uint8_t r) { return sb::subyte_t<0, 2, 0, sb::type_enum::ieee>{ r }; }, 2);
    dump("fp2 (S1E0M1 ieee)", [](std::uint8_t r) { return sb::subyte_t<1, 0, 1, sb::type_enum::ieee>{ r }; }, 2);
    dump("int2 (S1E1M0 ieee)", [](std::uint8_t r) { return sb::subyte_t<1, 1, 0, sb::type_enum::ieee>{ r }; }, 2);

    dump("ufp2 (S0E0M2 ocp_fp)", [](std::uint8_t r) { return sb::subyte_t<0, 0, 2, sb::type_enum::ocp_fp>{ r }; }, 2);
    dump("ufp2 (S0E1M1 ocp_fp)", [](std::uint8_t r) { return sb::subyte_t<0, 1, 1, sb::type_enum::ocp_fp>{ r }; }, 2);
    dump("fp2 (S1E0M1 ocp_fp)", [](std::uint8_t r) { return sb::subyte_t<1, 0, 1, sb::type_enum::ocp_fp>{ r }; }, 2);

    dump("ufp2 (S0E0M2 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<0, 0, 2, sb::type_enum::ocp_mx>{ r }; }, 2);
    dump("ufp2 (S0E1M1 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<0, 1, 1, sb::type_enum::ocp_mx>{ r }; }, 2);
    dump("uint2 (S0E2M0 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<0, 2, 0, sb::type_enum::ocp_mx>{ r }; }, 2);
    dump("fp2 (S1E0M1 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<1, 0, 1, sb::type_enum::ocp_mx>{ r }; }, 2);
    dump("int2 (S1E1M0 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<1, 1, 0, sb::type_enum::ocp_mx>{ r }; }, 2);

    dump("ufp2 (S0E0M2 fnuz)", [](std::uint8_t r) { return sb::subyte_t<0, 0, 2, sb::type_enum::fnuz>{ r }; }, 2);
    dump("ufp2 (S0E1M1 fnuz)", [](std::uint8_t r) { return sb::subyte_t<0, 1, 1, sb::type_enum::fnuz>{ r }; }, 2);
    dump("fp2 (S1E0M1 fnuz)", [](std::uint8_t r) { return sb::subyte_t<1, 0, 1, sb::type_enum::fnuz>{ r }; }, 2);
    dump("int2 (S1E1M0 fnuz)", [](std::uint8_t r) { return sb::subyte_t<1, 1, 0, sb::type_enum::fnuz>{ r }; }, 2);

    dump("ufp3 (S0E0M3 ieee)", [](std::uint8_t r) { return sb::subyte_t<0, 0, 3, sb::type_enum::ieee>{ r }; }, 3);
    dump("ufp3 (S0E1M2 ieee)", [](std::uint8_t r) { return sb::subyte_t<0, 1, 2, sb::type_enum::ieee>{ r }; }, 3);
    dump("ufp3 (S0E2M1 ieee)", [](std::uint8_t r) { return sb::subyte_t<0, 2, 1, sb::type_enum::ieee>{ r }; }, 3);
    dump("uint3 (S0E3M0 ieee)", [](std::uint8_t r) { return sb::subyte_t<0, 3, 0, sb::type_enum::ieee>{ r }; }, 3);
    dump("fp3 (S1E0M2 ieee)", [](std::uint8_t r) { return sb::subyte_t<1, 0, 2, sb::type_enum::ieee>{ r }; }, 3);
    dump("fp3 (S1E1M1 ieee)", [](std::uint8_t r) { return sb::subyte_t<1, 1, 1, sb::type_enum::ieee>{ r }; }, 3);
    dump("int3 (S1E2M0 ieee)", [](std::uint8_t r) { return sb::subyte_t<1, 2, 0, sb::type_enum::ieee>{ r }; }, 3);

    dump("ufp3 (S0E0M3 ocp_fp)", [](std::uint8_t r) { return sb::subyte_t<0, 0, 3, sb::type_enum::ocp_fp>{ r }; }, 3);
    dump("ufp3 (S0E1M2 ocp_fp)", [](std::uint8_t r) { return sb::subyte_t<0, 1, 2, sb::type_enum::ocp_fp>{ r }; }, 3);
    dump("ufp3 (S0E2M1 ocp_fp)", [](std::uint8_t r) { return sb::subyte_t<0, 2, 1, sb::type_enum::ocp_fp>{ r }; }, 3);
    dump("fp3 (S1E0M2 ocp_fp)", [](std::uint8_t r) { return sb::subyte_t<1, 0, 2, sb::type_enum::ocp_fp>{ r }; }, 3);
    dump("fp3 (S1E1M1 ocp_fp)", [](std::uint8_t r) { return sb::subyte_t<1, 1, 1, sb::type_enum::ocp_fp>{ r }; }, 3);

    dump("ufp3 (S0E0M3 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<0, 0, 3, sb::type_enum::ocp_mx>{ r }; }, 3);
    dump("ufp3 (S0E1M2 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<0, 1, 2, sb::type_enum::ocp_mx>{ r }; }, 3);
    dump("ufp3 (S0E2M1 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<0, 2, 1, sb::type_enum::ocp_mx>{ r }; }, 3);
    dump("uint3 (S0E3M0 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<0, 3, 0, sb::type_enum::ocp_mx>{ r }; }, 3);
    dump("fp3 (S1E0M2 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<1, 0, 2, sb::type_enum::ocp_mx>{ r }; }, 3);
    dump("fp3 (S1E1M1 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<1, 1, 1, sb::type_enum::ocp_mx>{ r }; }, 3);
    dump("int3 (S1E2M0 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<1, 2, 0, sb::type_enum::ocp_mx>{ r }; }, 3);

    dump("ufp3 (S0E0M3 fnuz)", [](std::uint8_t r) { return sb::subyte_t<0, 0, 3, sb::type_enum::fnuz>{ r }; }, 3);
    dump("ufp3 (S0E1M2 fnuz)", [](std::uint8_t r) { return sb::subyte_t<0, 1, 2, sb::type_enum::fnuz>{ r }; }, 3);
    dump("ufp3 (S0E2M1 fnuz)", [](std::uint8_t r) { return sb::subyte_t<0, 2, 1, sb::type_enum::fnuz>{ r }; }, 3);
    dump("fp3 (S1E0M2 fnuz)", [](std::uint8_t r) { return sb::subyte_t<1, 0, 2, sb::type_enum::fnuz>{ r }; }, 3);
    dump("fp3 (S1E1M1 fnuz)", [](std::uint8_t r) { return sb::subyte_t<1, 1, 1, sb::type_enum::fnuz>{ r }; }, 3);
    dump("int3 (S1E2M0 fnuz)", [](std::uint8_t r) { return sb::subyte_t<1, 2, 0, sb::type_enum::fnuz>{ r }; }, 3);

    dump("ufp4 (S0E0M4 ieee)", [](std::uint8_t r) { return sb::subyte_t<0, 0, 4, sb::type_enum::ieee>{ r }; }, 4);
    dump("ufp4 (S0E1M3 ieee)", [](std::uint8_t r) { return sb::subyte_t<0, 1, 3, sb::type_enum::ieee>{ r }; }, 4);
    dump("ufp4 (S0E2M2 ieee)", [](std::uint8_t r) { return sb::subyte_t<0, 2, 2, sb::type_enum::ieee>{ r }; }, 4);
    dump("ufp4 (S0E3M1 ieee)", [](std::uint8_t r) { return sb::subyte_t<0, 3, 1, sb::type_enum::ieee>{ r }; }, 4);
    dump("uint4 (S0E4M0 ieee)", [](std::uint8_t r) { return sb::subyte_t<0, 4, 0, sb::type_enum::ieee>{ r }; }, 4);
    dump("fp4 (S1E0M3 ieee)", [](std::uint8_t r) { return sb::subyte_t<1, 0, 3, sb::type_enum::ieee>{ r }; }, 4);
    dump("fp4 (S1E1M2 ieee)", [](std::uint8_t r) { return sb::subyte_t<1, 1, 2, sb::type_enum::ieee>{ r }; }, 4);
    dump("fp4 (S1E2M1 ieee)", [](std::uint8_t r) { return sb::subyte_t<1, 2, 1, sb::type_enum::ieee>{ r }; }, 4);
    dump("int4 (S1E3M0 ieee)", [](std::uint8_t r) { return sb::subyte_t<1, 3, 0, sb::type_enum::ieee>{ r }; }, 4);

    dump("ufp4 (S0E0M4 ocp_fp)", [](std::uint8_t r) { return sb::subyte_t<0, 0, 4, sb::type_enum::ocp_fp>{ r }; }, 4);
    dump("ufp4 (S0E1M3 ocp_fp)", [](std::uint8_t r) { return sb::subyte_t<0, 1, 3, sb::type_enum::ocp_fp>{ r }; }, 4);
    dump("ufp4 (S0E2M2 ocp_fp)", [](std::uint8_t r) { return sb::subyte_t<0, 2, 2, sb::type_enum::ocp_fp>{ r }; }, 4);
    dump("ufp4 (S0E3M1 ocp_fp)", [](std::uint8_t r) { return sb::subyte_t<0, 3, 1, sb::type_enum::ocp_fp>{ r }; }, 4);
    dump("fp4 (S1E0M3 ocp_fp)", [](std::uint8_t r) { return sb::subyte_t<1, 0, 3, sb::type_enum::ocp_fp>{ r }; }, 4);
    dump("fp4 (S1E1M2 ocp_fp)", [](std::uint8_t r) { return sb::subyte_t<1, 1, 2, sb::type_enum::ocp_fp>{ r }; }, 4);
    dump("fp4 (S1E2M1 ocp_fp)", [](std::uint8_t r) { return sb::subyte_t<1, 2, 1, sb::type_enum::ocp_fp>{ r }; }, 4);

    dump("ufp4 (S0E0M4 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<0, 0, 4, sb::type_enum::ocp_mx>{ r }; }, 4);
    dump("ufp4 (S0E1M3 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<0, 1, 3, sb::type_enum::ocp_mx>{ r }; }, 4);
    dump("ufp4 (S0E2M2 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<0, 2, 2, sb::type_enum::ocp_mx>{ r }; }, 4);
    dump("ufp4 (S0E3M1 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<0, 3, 1, sb::type_enum::ocp_mx>{ r }; }, 4);
    dump("uint4 (S0E4M0 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<0, 4, 0, sb::type_enum::ocp_mx>{ r }; }, 4);
    dump("fp4 (S1E0M3 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<1, 0, 3, sb::type_enum::ocp_mx>{ r }; }, 4);
    dump("fp4 (S1E1M2 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<1, 1, 2, sb::type_enum::ocp_mx>{ r }; }, 4);
    dump("fp4 (S1E2M1 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<1, 2, 1, sb::type_enum::ocp_mx>{ r }; }, 4);
    dump("int4 (S1E3M0 ocp_mx)", [](std::uint8_t r) { return sb::subyte_t<1, 3, 0, sb::type_enum::ocp_mx>{ r }; }, 4);

    dump("ufp4 (S0E0M4 fnuz)", [](std::uint8_t r) { return sb::subyte_t<0, 0, 4, sb::type_enum::fnuz>{ r }; }, 4);
    dump("ufp4 (S0E1M3 fnuz)", [](std::uint8_t r) { return sb::subyte_t<0, 1, 3, sb::type_enum::fnuz>{ r }; }, 4);
    dump("ufp4 (S0E2M2 fnuz)", [](std::uint8_t r) { return sb::subyte_t<0, 2, 2, sb::type_enum::fnuz>{ r }; }, 4);
    dump("ufp4 (S0E3M1 fnuz)", [](std::uint8_t r) { return sb::subyte_t<0, 3, 1, sb::type_enum::fnuz>{ r }; }, 4);
    dump("fp4 (S1E0M3 fnuz)", [](std::uint8_t r) { return sb::subyte_t<1, 0, 3, sb::type_enum::fnuz>{ r }; }, 4);
    dump("fp4 (S1E1M2 fnuz)", [](std::uint8_t r) { return sb::subyte_t<1, 1, 2, sb::type_enum::fnuz>{ r }; }, 4);
    dump("fp4 (S1E2M1 fnuz)", [](std::uint8_t r) { return sb::subyte_t<1, 2, 1, sb::type_enum::fnuz>{ r }; }, 4);
    dump("int4 (S1E3M0 fnuz)", [](std::uint8_t r) { return sb::subyte_t<1, 3, 0, sb::type_enum::fnuz>{ r }; }, 4);

    auto enc_one = [&](const char* tag, auto make_from_fp16, float xf) {
        const std::float16_t h = static_cast<std::float16_t>(xf);
        auto v = make_from_fp16(h);
        std::cout << tag
            << " in_f32=" << xf
            << " -> raw=" << unsigned(v.raw_bits())
            << " -> back_f32=" << static_cast<float>(static_cast<std::float16_t>(v))
            << "\n";
        };

    auto enc_suite = [&](const char* type_name, auto make_from_fp16) {
        std::cout << "\n[ENC] " << type_name << "\n";
        enc_one(" +0   ", make_from_fp16, 0.0f);
        enc_one(" -0   ", make_from_fp16, -0.0f);
        enc_one(" +inf ", make_from_fp16, std::numeric_limits<float>::infinity());
        enc_one(" -inf ", make_from_fp16, -std::numeric_limits<float>::infinity());
        enc_one(" +NaN  ", make_from_fp16, std::numeric_limits<float>::quiet_NaN());
        enc_one(" -NaN  ", make_from_fp16, -std::numeric_limits<float>::quiet_NaN());
        enc_one(" +sat ", make_from_fp16, 123.456f);
        enc_one(" -sat ", make_from_fp16, -123.456f);
        enc_one(" +0.1 ", make_from_fp16, 0.1f);
        enc_one(" +0.2 ", make_from_fp16, 0.2f);
        enc_one(" +0.3 ", make_from_fp16, 0.3f);
        enc_one(" +0.4 ", make_from_fp16, 0.4f);
        enc_one(" +0.5 ", make_from_fp16, 0.5f);
        enc_one(" +0.6 ", make_from_fp16, 0.6f);
        enc_one(" +0.7 ", make_from_fp16, 0.7f);
        enc_one(" +0.8 ", make_from_fp16, 0.8f);
        enc_one(" +0.9 ", make_from_fp16, 0.9f);
        enc_one(" +1 ",   make_from_fp16, 1.0f);
        enc_one(" -0.1 ", make_from_fp16, -0.1f);
        enc_one(" -0.2 ", make_from_fp16, -0.2f);
        enc_one(" -0.3 ", make_from_fp16, -0.3f);
        enc_one(" -0.4 ", make_from_fp16, -0.4f);
        enc_one(" -0.5 ", make_from_fp16, -0.5f);
        enc_one(" -0.6 ", make_from_fp16, -0.6f);
        enc_one(" -0.7 ", make_from_fp16, -0.7f);
        enc_one(" -0.8 ", make_from_fp16, -0.8f);
        enc_one(" -0.9 ", make_from_fp16, -0.9f);
        enc_one(" -1 ",   make_from_fp16, -1.0f);
        };

    enc_suite("ufp3 (S0E0M3 ieee)", [](std::float16_t h) { return sb::subyte_t<0, 0, 3, sb::type_enum::ieee>{ h }; });
    enc_suite("ufp3 (S0E1M2 ieee)", [](std::float16_t h) { return sb::subyte_t<0, 1, 2, sb::type_enum::ieee>{ h }; });
    enc_suite("ufp3 (S0E2M1 ieee)", [](std::float16_t h) { return sb::subyte_t<0, 2, 1, sb::type_enum::ieee>{ h }; });
    enc_suite("uint3 (S0E3M0 ieee)", [](std::float16_t h) { return sb::subyte_t<0, 3, 0, sb::type_enum::ieee>{ h }; });
    enc_suite("fp3 (S1E0M2 ieee)", [](std::float16_t h) { return sb::subyte_t<1, 0, 2, sb::type_enum::ieee>{ h }; });
    enc_suite("fp3 (S1E1M1 ieee)", [](std::float16_t h) { return sb::subyte_t<1, 1, 1, sb::type_enum::ieee>{ h }; });
    enc_suite("int3 (S1E2M0 ieee)", [](std::float16_t h) { return sb::subyte_t<1, 2, 0, sb::type_enum::ieee>{ h }; });

    enc_suite("ufp3 (S0E0M3 ocp_fp)", [](std::float16_t h) { return sb::subyte_t<0, 0, 3, sb::type_enum::ocp_fp>{ h }; });
    enc_suite("ufp3 (S0E1M2 ocp_fp)", [](std::float16_t h) { return sb::subyte_t<0, 1, 2, sb::type_enum::ocp_fp>{ h }; });
    enc_suite("ufp3 (S0E2M1 ocp_fp)", [](std::float16_t h) { return sb::subyte_t<0, 2, 1, sb::type_enum::ocp_fp>{ h }; });
    enc_suite("fp3 (S1E0M2 ocp_fp)", [](std::float16_t h) { return sb::subyte_t<1, 0, 2, sb::type_enum::ocp_fp>{ h }; });
    enc_suite("fp3 (S1E1M1 ocp_fp)", [](std::float16_t h) { return sb::subyte_t<1, 1, 1, sb::type_enum::ocp_fp>{ h }; });

    enc_suite("ufp3 (S0E0M3 ocp_mx)", [](std::float16_t h) { return sb::subyte_t<0, 0, 3, sb::type_enum::ocp_mx>{ h }; });
    enc_suite("ufp3 (S0E1M2 ocp_mx)", [](std::float16_t h) { return sb::subyte_t<0, 1, 2, sb::type_enum::ocp_mx>{ h }; });
    enc_suite("ufp3 (S0E2M1 ocp_mx)", [](std::float16_t h) { return sb::subyte_t<0, 2, 1, sb::type_enum::ocp_mx>{ h }; });
    enc_suite("uint3 (S0E3M0 ocp_mx)", [](std::float16_t h) { return sb::subyte_t<0, 3, 0, sb::type_enum::ocp_mx>{ h }; });
    enc_suite("fp3 (S1E0M2 ocp_mx)", [](std::float16_t h) { return sb::subyte_t<1, 0, 2, sb::type_enum::ocp_mx>{ h }; });
    enc_suite("fp3 (S1E1M1 ocp_mx)", [](std::float16_t h) { return sb::subyte_t<1, 1, 1, sb::type_enum::ocp_mx>{ h }; });
    enc_suite("int3 (S1E2M0 ocp_mx)", [](std::float16_t h) { return sb::subyte_t<1, 2, 0, sb::type_enum::ocp_mx>{ h }; });

    enc_suite("ufp3 (S0E0M3 fnuz)", [](std::float16_t h) { return sb::subyte_t<0, 0, 3, sb::type_enum::fnuz>{ h }; });
    enc_suite("ufp3 (S0E1M2 fnuz)", [](std::float16_t h) { return sb::subyte_t<0, 1, 2, sb::type_enum::fnuz>{ h }; });
    enc_suite("ufp3 (S0E2M1 fnuz)", [](std::float16_t h) { return sb::subyte_t<0, 2, 1, sb::type_enum::fnuz>{ h }; });
    enc_suite("fp3 (S1E0M2 fnuz)", [](std::float16_t h) { return sb::subyte_t<1, 0, 2, sb::type_enum::fnuz>{ h }; });
    enc_suite("fp3 (S1E1M1 fnuz)", [](std::float16_t h) { return sb::subyte_t<1, 1, 1, sb::type_enum::fnuz>{ h }; });
    enc_suite("int3 (S1E2M0 fnuz)", [](std::float16_t h) { return sb::subyte_t<1, 2, 0, sb::type_enum::fnuz>{ h }; });

    return 0;
}
