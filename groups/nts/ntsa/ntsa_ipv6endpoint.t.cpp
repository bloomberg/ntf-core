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

#include <ntscfg_test.h>

#include <bsls_ident.h>
BSLS_IDENT_RCSID(ntsa_ipv6endpoint_t_cpp, "$Id$ $CSID$")

#include <ntsa_ipv6endpoint.h>

using namespace BloombergLP;

namespace BloombergLP {
namespace ntsa {

// Provide tests for 'ntsa::Ipv6Endpoint'.
class Ipv6EndpointTest
{
  public:
    // TODO
    static void verify();

    // Test formatting: the longest representation, including the scope ID.
    static void verifyFormattingMaximumLength();
};

NTSCFG_TEST_FUNCTION(ntsa::Ipv6EndpointTest::verify)
{
    {
        ntsa::Ipv6Endpoint ipv6Endpoint;
        
        bool valid = ipv6Endpoint.parse("[::1]:12345");
        NTSCFG_TEST_TRUE(valid);

        NTSCFG_TEST_EQ(ipv6Endpoint.host(), ntsa::Ipv6Address::loopback());
        NTSCFG_TEST_EQ(ipv6Endpoint.port(), 12345);
    }

    {
        ntsa::Ipv6Endpoint ipv6Endpoint;
    
        bool valid = ipv6Endpoint.parse("::1:12345");
        NTSCFG_TEST_FALSE(valid);
    }

    {
        ntsa::Ipv6Endpoint ipv6Endpoint;

        bool valid = ipv6Endpoint.parse("[::1:12345");
        NTSCFG_TEST_FALSE(valid);
    }

    {
        ntsa::Ipv6Endpoint ipv6Endpoint;

        bool valid = ipv6Endpoint.parse("::1]:12345");
        NTSCFG_TEST_FALSE(valid);
    }
}

NTSCFG_TEST_FUNCTION(ntsa::Ipv6EndpointTest::verifyFormattingMaximumLength)
{
    const char k_EXPECTED[] =
        "[ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff%4294967295]:65535";

    NTSCFG_TEST_EQ(sizeof k_EXPECTED - 1, ntsa::Ipv6Endpoint::MAX_TEXT_LENGTH);

    ntsa::Ipv6Address address("ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff");
    address.setScopeId(4294967295U);

    ntsa::Ipv6Endpoint ipv6Endpoint(address, 65535);

    char buffer[ntsa::Ipv6Endpoint::MAX_TEXT_LENGTH + 1];
    bsl::memset(buffer, 0x7F, sizeof buffer);

    const bsl::size_t size = ipv6Endpoint.format(buffer, sizeof buffer);

    NTSCFG_TEST_EQ(size, sizeof k_EXPECTED - 1);
    NTSCFG_TEST_EQ(bsl::strcmp(buffer, k_EXPECTED), 0);

    NTSCFG_TEST_EQ(ipv6Endpoint.text(), k_EXPECTED);
}

}  // close namespace ntsa
}  // close namespace BloombergLP
