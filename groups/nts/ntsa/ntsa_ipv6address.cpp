// Copyright 2020-2023 Bloomberg Finance L.P.
// SPDX-License-Identifier: Apache-2.0
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <ntsa_ipv6address.h>

#include <bsls_ident.h>
BSLS_IDENT_RCSID(ntsa_ipv6address_cpp, "$Id$ $CSID$")

#include <bslim_printer.h>
#include <bsl_cstdio.h>
#include <bsl_cstdlib.h>
#include <bsl_cstring.h>
#include <bsl_sstream.h>

namespace BloombergLP {
namespace ntsa {

class Ipv6Address::Impl
{
  public:
    /// Throw an exception indicating the specified 'text' is in an invalid
    /// format.
    static void throwIpv6InvalidFormat(const bslstl::StringRef& text);

    /// Return true if the specified 'size' will cause a read underflow,
    /// otherwise return false.
    static bool checkIpv6BufferUnderflow(bsl::size_t size);

    /// Return true if the specified 'size' will cause a write overflow,
    /// otherwise return false.
    static bool checkIpv6BufferOverflow(bsl::size_t size);
};

void Ipv6Address::Impl::throwIpv6InvalidFormat(const bslstl::StringRef& text)
{
    bsl::stringstream ss;
    ss << "Failed to parse IPv6 address: the text '" << text << "' is invalid";

    NTSCFG_THROW(ss.str());
}

bool Ipv6Address::Impl::checkIpv6BufferUnderflow(bsl::size_t size)
{
    if (size < 16) {
        return false;
    }

    return true;
}

bool Ipv6Address::Impl::checkIpv6BufferOverflow(bsl::size_t size)
{
    if (size < 16) {
        return false;
    }

    return true;
}

Ipv6Address::Ipv6Address(const bslstl::StringRef& text)
{
    d_value.d_byQword[0] = 0;
    d_value.d_byQword[1] = 0;
    d_scopeId            = 0;

    if (!this->parse(text)) {
        Impl::throwIpv6InvalidFormat(text);
    }
}

Ipv6Address& Ipv6Address::operator=(const bslstl::StringRef& text)
{
    if (!this->parse(text)) {
        Impl::throwIpv6InvalidFormat(text);
    }

    return *this;
}

bool Ipv6Address::parse(const bslstl::StringRef& text) NTSCFG_NOEXCEPT
{
    BSLMF_ASSERT(sizeof d_value == 16);
    BSLMF_ASSERT(sizeof d_scopeId == 4);

    this->reset();

    // The text has the form "<address>[%<scope-id>]". The address is either
    // eight groups of one to four hexadecimal digits separated by single
    // colons, or at most seven such groups with a single "::" standing in for
    // one or more groups of zeros, as described in RFC 4291 section 2.2.
    // Addresses with an embedded IPv4 address, e.g. "::ffff:1.2.3.4", are not
    // supported.

    const char* const begin = text.data();
    const char* const end   = begin + text.size();

    const char* addressEnd = begin;
    while (addressEnd != end && *addressEnd != '%') {
        ++addressEnd;
    }

    bsl::uint16_t group[8];
    bsl::size_t   numGroups = 0;
    bool          hasGap    = false;
    bsl::size_t   gapIndex  = 0;

    const char* current = begin;

    if (current != addressEnd && *current == ':') {
        ++current;
        if (current == addressEnd || *current != ':') {
            return false;
        }

        ++current;
        hasGap = true;
    }

    while (current != addressEnd) {
        if (numGroups == 8) {
            return false;
        }

        bsl::uint16_t value     = 0;
        bsl::size_t   numDigits = 0;

        while (current != addressEnd && *current != ':') {
            const char    ch = *current;
            bsl::uint16_t digit;

            if (ch >= '0' && ch <= '9') {
                digit = static_cast<bsl::uint16_t>(ch - '0');
            }
            else if (ch >= 'a' && ch <= 'f') {
                digit = static_cast<bsl::uint16_t>(ch - 'a' + 10);
            }
            else if (ch >= 'A' && ch <= 'F') {
                digit = static_cast<bsl::uint16_t>(ch - 'A' + 10);
            }
            else {
                return false;
            }

            if (++numDigits > 4) {
                return false;
            }

            value = static_cast<bsl::uint16_t>((value << 4) | digit);
            ++current;
        }

        if (numDigits == 0) {
            return false;
        }

        group[numGroups++] = value;

        if (current == addressEnd) {
            break;
        }

        ++current;

        if (current == addressEnd) {
            return false;
        }

        if (*current == ':') {
            if (hasGap) {
                return false;
            }

            ++current;
            hasGap   = true;
            gapIndex = numGroups;
        }
    }

    if (hasGap ? numGroups > 7 : numGroups != 8) {
        return false;
    }

    ntsa::Ipv6ScopeId scopeId = 0;

    if (addressEnd != end) {
        const char* const scopeBegin = addressEnd + 1;

        if (!ntsa::Ipv6ScopeIdUtil::parse(&scopeId,
                                          scopeBegin,
                                          end - scopeBegin))
        {
            return false;
        }
    }

    bsl::size_t outputIndex = 0;

    for (bsl::size_t i = 0; i < numGroups; ++i) {
        if (hasGap && i == gapIndex) {
            outputIndex += 8 - numGroups;
        }

        d_value.d_asBytes[2 * outputIndex + 0] =
            static_cast<bsl::uint8_t>(group[i] >> 8);

        d_value.d_asBytes[2 * outputIndex + 1] =
            static_cast<bsl::uint8_t>(group[i]);

        ++outputIndex;
    }

    d_scopeId = scopeId;

    return true;
}

bsl::size_t Ipv6Address::copyFrom(const void* source,
                                  bsl::size_t size) NTSCFG_NOEXCEPT
{
    if (!Impl::checkIpv6BufferUnderflow(size)) {
        return 0;
    }

    const char* position = static_cast<const char*>(source);
    bsl::memcpy(&d_value, position, sizeof d_value);

    return sizeof d_value;
}

bsl::size_t Ipv6Address::copyTo(void*       destination,
                                bsl::size_t capacity) const NTSCFG_NOEXCEPT
{
    if (!Impl::checkIpv6BufferOverflow(capacity)) {
        return 0;
    }

    char* target = static_cast<char*>(destination);
    bsl::memcpy(target, &d_value, sizeof d_value);

    return sizeof d_value;
}

bsl::size_t Ipv6Address::format(char*       buffer,
                                bsl::size_t capacity,
                                bool        collapse) const NTSCFG_NOEXCEPT
{
    if (capacity < ntsa::Ipv6Address::MAX_TEXT_LENGTH + 1) {
        if (capacity > 0) {
            buffer[0] = 0;
        }

        return 0;
    }

    bsl::uint16_t group[8];
    for (bsl::size_t i = 0; i < 8; ++i) {
        group[i] = static_cast<bsl::uint16_t>(
            (static_cast<bsl::uint16_t>(d_value.d_asBytes[2 * i]) << 8) |
            d_value.d_asBytes[2 * i + 1]);
    }

    // Find the first longest run of two or more groups of zeros, which is
    // replaced by "::" as required by RFC 5952 section 4.2.

    bsl::size_t gapBegin = 8;
    bsl::size_t gapEnd   = 8;

    if (collapse) {
        bsl::size_t gapLength = 1;

        bsl::size_t i = 0;
        while (i < 8) {
            if (group[i] != 0) {
                ++i;
                continue;
            }

            bsl::size_t j = i;
            while (j < 8 && group[j] == 0) {
                ++j;
            }

            if (j - i > gapLength) {
                gapBegin  = i;
                gapEnd    = j;
                gapLength = j - i;
            }

            i = j;
        }
    }

    static const char k_HEX[] = "0123456789abcdef";

    char* target = buffer;

    for (bsl::size_t i = 0; i < 8; ++i) {
        if (i == gapBegin) {
            *target++ = ':';
            *target++ = ':';

            i = gapEnd - 1;
            continue;
        }

        if (i > 0 && i != gapEnd) {
            *target++ = ':';
        }

        const bsl::uint16_t value = group[i];

        bool leading = true;
        for (int shift = 12; shift >= 0; shift -= 4) {
            const bsl::uint16_t nibble =
                static_cast<bsl::uint16_t>((value >> shift) & 0x0F);

            if (nibble != 0 || shift == 0 || !leading) {
                *target++ = k_HEX[nibble];
                leading   = false;
            }
        }
    }

    if (d_scopeId > 0) {
        *target++ = '%';

        bsl::uint32_t value = d_scopeId;

        char* head = target;

        while (true) {
            const bsl::uint32_t digit = static_cast<bsl::uint32_t>(value % 10);

            *target++ = static_cast<char>('0' + digit);

            value /= 10;
            if (value == 0) {
                break;
            }
        }

        char* tail = target - 1;

        for (; head < tail; ++head, --tail) {
            const char temp = *head;
            *head           = *tail;
            *tail           = temp;
        }
    }

    *target = 0;

    return static_cast<bsl::size_t>(target - buffer);
}

Ipv6Address Ipv6Address::any() NTSCFG_NOEXCEPT
{
    Ipv6Address result;
    result.d_value.d_byQword[0] = 0;
    result.d_value.d_byQword[1] = 0;
    return result;
}

Ipv6Address Ipv6Address::loopback() NTSCFG_NOEXCEPT
{
    Ipv6Address result;
#if defined(BSLS_PLATFORM_IS_BIG_ENDIAN)
    result.d_value.d_byQword[0] = 0x0000000000000000ULL;
    result.d_value.d_byQword[1] = 0x0000000000000001ULL;
#else
    result.d_value.d_byQword[0] = 0x0000000000000000ULL;
    result.d_value.d_byQword[1] = 0x0100000000000000ULL;
#endif
    return result;
}

bsl::string Ipv6Address::text() const
{
    char              buffer[ntsa::Ipv6Address::MAX_TEXT_LENGTH + 1];
    const bsl::size_t size = Ipv6Address::format(buffer, sizeof buffer);

    return bsl::string(buffer, buffer + size);
}

bsl::ostream& Ipv6Address::print(bsl::ostream& stream,
                                 int           level,
                                 int           spacesPerLevel) const
{
    char              buffer[ntsa::Ipv6Address::MAX_TEXT_LENGTH + 1];
    const bsl::size_t size = Ipv6Address::format(buffer, sizeof buffer);

    bslim::Printer printer(&stream, level, spacesPerLevel);
    printer.start(true);
    stream.write(buffer, size);
    printer.end(true);

    return stream;
}

}  // close package namespace
}  // close enterprise namespace
