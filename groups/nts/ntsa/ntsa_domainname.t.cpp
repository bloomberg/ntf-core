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
BSLS_IDENT_RCSID(ntsa_domainname_t_cpp, "$Id$ $CSID$")

#include <ntsa_domainname.h>

using namespace BloombergLP;

namespace BloombergLP {
namespace ntsa {

// Provide tests for 'ntsa::DomainName'.
class DomainNameTest
{
  public:
    // Test parsing, including invalid and empty input, equality, and
    // comparison.
    static void verifyParsing();

    // Test parsing: name and domain parts, including empty parts.
    static void verifyParsingNameAndDomain();

    // Test hashing.
    static void verifyHashing();
};

NTSCFG_TEST_FUNCTION(ntsa::DomainNameTest::verifyParsing)
{
    bool valid;
    bool equals;
    bool less;

    {
        ntsa::DomainName domainName;

        valid = domainName.parse(".");
        NTSCFG_TEST_FALSE(valid);

        valid = domainName.parse(".foo");
        NTSCFG_TEST_FALSE(valid);

        valid = domainName.parse("bar.");
        NTSCFG_TEST_TRUE(valid);

        valid = domainName.parse("-foo");
        NTSCFG_TEST_FALSE(valid);

        valid = domainName.parse("bar-");
        NTSCFG_TEST_FALSE(valid);

        // Underscore are actually forbidden in domain names but in practice
        // many hostnames contain underscores so this implementation accepts
        // them.
        valid = domainName.parse("foo_bar");
        NTSCFG_TEST_TRUE(valid);

        valid = domainName.parse("foo..bar");
        NTSCFG_TEST_FALSE(valid);
    }

    {
        ntsa::DomainName domainName;
        valid = domainName.parse("foo.bar.baz");
        NTSCFG_TEST_TRUE(valid);

        equals = domainName.equals("foo.bar.baz");
        NTSCFG_TEST_TRUE(equals);

        equals = domainName.equals("FOO.BAR.BAZ");
        NTSCFG_TEST_TRUE(equals);

        equals = domainName.equals("FoO.BaR.BaZ");
        NTSCFG_TEST_TRUE(equals);
    }

    {
        ntsa::DomainName domainName;
        valid = domainName.parse("FOO.BAR.BAZ");
        NTSCFG_TEST_TRUE(valid);

        equals = domainName.equals("foo.bar.baz");
        NTSCFG_TEST_TRUE(equals);

        equals = domainName.equals("FOO.BAR.BAZ");
        NTSCFG_TEST_TRUE(equals);

        equals = domainName.equals("FoO.BaR.BaZ");
        NTSCFG_TEST_TRUE(equals);
    }

    {
        ntsa::DomainName domainName1;
        valid = domainName1.parse("foo.bar.baz");
        NTSCFG_TEST_TRUE(valid);

        ntsa::DomainName domainName2;
        valid = domainName2.parse("FOO.BAR.BAZ");
        NTSCFG_TEST_TRUE(valid);

        bsl::string text1 = domainName1.text();
        bsl::string text2 = domainName2.text();

        NTSCFG_TEST_EQ(text1, text2);
        NTSCFG_TEST_EQ(text2, "foo.bar.baz");

        equals = domainName1.equals(domainName2);
    }

    {
        ntsa::DomainName domainName1;
        valid = domainName1.parse("abc.def.ghi");
        NTSCFG_TEST_TRUE(valid);

        ntsa::DomainName domainName2;
        valid = domainName2.parse("ABC.DEF.GHI");
        NTSCFG_TEST_TRUE(valid);

        less = domainName1.less(domainName2);
        NTSCFG_TEST_FALSE(less);

        less = domainName2.less(domainName1);
        NTSCFG_TEST_FALSE(less);
    }

    {
        ntsa::DomainName domainName1;
        valid = domainName1.parse("abc.def.ghi");
        NTSCFG_TEST_TRUE(valid);

        ntsa::DomainName domainName2;
        valid = domainName2.parse("JKL.MNO.PQR");
        NTSCFG_TEST_TRUE(valid);

        less = domainName1.less(domainName2);
        NTSCFG_TEST_TRUE(less);

        less = domainName2.less(domainName1);
        NTSCFG_TEST_FALSE(less);
    }

    {
        bslstl::StringRef name;
        bool              found;

        ntsa::DomainName domainName;
        valid = domainName.parse("foo.bar.baz");
        NTSCFG_TEST_TRUE(valid);

        equals = domainName.equals("foo.bar.baz");
        NTSCFG_TEST_TRUE(equals);

        name = domainName.name();
        NTSCFG_TEST_EQ(name, "foo");

        ntsa::DomainName parentDomainName;
        found = domainName.domain(&parentDomainName);
        NTSCFG_TEST_TRUE(found);

        equals = parentDomainName.equals("bar.baz");
        NTSCFG_TEST_TRUE(equals);

        name = parentDomainName.name();
        NTSCFG_TEST_EQ(name, "bar");

        ntsa::DomainName grandParentDomainName;
        found = parentDomainName.domain(&grandParentDomainName);
        NTSCFG_TEST_TRUE(found);

        equals = grandParentDomainName.equals("baz");
        NTSCFG_TEST_TRUE(equals);

        name = grandParentDomainName.name();
        NTSCFG_TEST_EQ(name, "baz");

        ntsa::DomainName greatGrandParentDomainName;
        found = grandParentDomainName.domain(&greatGrandParentDomainName);
        NTSCFG_TEST_FALSE(found);
    }

    {
        ntsa::DomainName domainName("mail", "example.com");
        bsl::string      text = domainName.text();
        NTSCFG_TEST_EQ(text, "mail.example.com");
    }

    {
        ntsa::DomainName domainName;

        valid = domainName.parse("ab..cd", "ef");
        NTSCFG_TEST_FALSE(valid);

        valid = domainName.parse("ab", "cd..ef");
        NTSCFG_TEST_FALSE(valid);

        valid = domainName.parse("ab.", "cd");
        NTSCFG_TEST_FALSE(valid);

        valid = domainName.parse("ab", ".cd");
        NTSCFG_TEST_FALSE(valid);
    }

    struct Data {
        int         d_line;
        const char* d_text;
        bool        d_valid;
        const char* d_expectedText;
    };

    // clang-format off
    const Data k_DATA[] = {
        { __LINE__, "",          false, ""          },
        { __LINE__, ".",         false, ""          },
        { __LINE__, "-",         false, ""          },
        { __LINE__, "_",         false, ""          },

        { __LINE__, "..",        false, ""          },
        { __LINE__, ".-",        false, ""          },
        { __LINE__, "._",        false, ""          },

        { __LINE__, "-.",        false, ""          },
        { __LINE__, "--",        false, ""          },
        { __LINE__, "-_",        false, ""          },

        { __LINE__, "_.",        false, ""          },
        { __LINE__, "_-",        false, ""          },
        { __LINE__, "__",        false, ""          },

        { __LINE__, "foo.",      true,  "foo."      },
        { __LINE__, "FOO.",      true,  "foo."      },
        { __LINE__, ".foo",      false, ""          },
        { __LINE__, ".foo.",     false, ""          },

        { __LINE__, "foo-",      false, ""          },
        { __LINE__, "-foo",      false, ""          },
        { __LINE__, "-foo-",     false, ""          },

        { __LINE__, "foo_",      false, ""          },
        { __LINE__, "_foo",      false, ""          },
        { __LINE__, "_foo_",     false, ""          },

        { __LINE__, "foo.bar",   true,  "foo.bar"   },
        { __LINE__, "foo.BAR",   true,  "foo.bar"   },
        { __LINE__, "FOO.bar",   true,  "foo.bar"   },
        { __LINE__, "FOO.BAR",   true,  "foo.bar"   },
        { __LINE__, "foo.bar.",  true,  "foo.bar."  },
        { __LINE__, ".foo.bar",  false, ""          },
        { __LINE__, ".foo.bar.", false, ""          },

        { __LINE__, "foo-bar",   true,  "foo-bar"   },
        { __LINE__, "foo-BAR",   true,  "foo-bar"   },
        { __LINE__, "FOO-bar",   true,  "foo-bar"   },
        { __LINE__, "FOO-BAR",   true,  "foo-bar"   },
        { __LINE__, "foo-bar-",  false, ""          },
        { __LINE__, "-foo-bar",  false, ""          },
        { __LINE__, "-foo-bar-", false, ""          },

        { __LINE__, "foo_bar",   true,  "foo_bar"   },
        { __LINE__, "foo_BAR",   true,  "foo_bar"   },
        { __LINE__, "FOO_bar",   true,  "foo_bar"   },
        { __LINE__, "FOO_BAR",   true,  "foo_bar"   },
        { __LINE__, "foo_bar_",  false, ""          },
        { __LINE__, "_foo_bar",  false, ""          },
        { __LINE__, "_foo_bar_", false, ""          },

        // Accepted forms that are not technically legal according to RFC 1035.
        { __LINE__, "foo-.bar",  true,  "foo-.bar"  },
        { __LINE__, "foo.-bar",  true,  "foo.-bar"  },
        { __LINE__, "foo-.-bar", true,  "foo-.-bar" },

        // Also accepted but technically illegal.
        { __LINE__, "foo_.bar",  true,  "foo_.bar"  },
        { __LINE__, "foo._bar",  true,  "foo._bar"  },
        { __LINE__, "foo_._bar", true,  "foo_._bar" },

        { __LINE__, "foo..bar",  false, ""          },
        { __LINE__, "foo--bar",  true,  "foo--bar"  },
        { __LINE__, "foo__bar",  true,  "foo__bar"  },

        { __LINE__, "foo",       true,  "foo"       },
        { __LINE__, "foO",       true,  "foo"       },
        { __LINE__, "fOo",       true,  "foo"       },
        { __LINE__, "Foo",       true,  "foo"       },
        { __LINE__, "FOO",       true,  "foo"       }
    };
    // clang-format on

    const bsl::size_t k_DATA_COUNT = sizeof(k_DATA) / sizeof(k_DATA[0]);

    for (bsl::size_t i = 0; i < k_DATA_COUNT; ++i) {
        const Data& data = k_DATA[i];

        NTSCFG_TEST_LOG_DEBUG << "Testing line " << data.d_line
                              << ": text = '" << data.d_text << "'"
                              << NTSCFG_TEST_LOG_END;

        ntsa::DomainName domainName;

        valid = domainName.parse(data.d_text);
        NTSCFG_TEST_EQ(valid, data.d_valid);

        NTSCFG_TEST_EQ(domainName.text(), data.d_expectedText);
    }
}

NTSCFG_TEST_FUNCTION(ntsa::DomainNameTest::verifyParsingNameAndDomain)
{
    struct Data {
        int         d_line;
        const char* d_name;
        const char* d_domain;
        bool        d_valid;
        const char* d_expectedText;
    };

    // clang-format off
    const Data k_DATA[] = {
        { __LINE__, "",          "",          false, ""              },
        { __LINE__, ".",         "",          false, ""              },
        { __LINE__, "-",         "",          false, ""              },
        { __LINE__, "_",         "",          false, ""              },

        { __LINE__, ".",         ".",         false, ""              },
        { __LINE__, ".",         "-",         false, ""              },
        { __LINE__, ".",         "_",         false, ""              },

        { __LINE__, "-",         ".",         false, ""              },
        { __LINE__, "-",         "-",         false, ""              },
        { __LINE__, "-",         "_",         false, ""              },

        { __LINE__, "_",         ".",         false, ""              },
        { __LINE__, "_",         "-",         false, ""              },
        { __LINE__, "_",         "_",         false, ""              },

        { __LINE__, "",          "bar",       false, ""              },
        { __LINE__, ".",         "bar",       false, ""              },
        { __LINE__, "-",         "bar",       false, ""              },
        { __LINE__, "_",         "bar",       false, ""              },
        { __LINE__, "",          "bar.baz",   false, ""              },

        { __LINE__, "foo",       "",          true,  "foo."          },
        { __LINE__, "foo",       ".",         false, ""              },
        { __LINE__, "foo",       "-",         false, ""              },
        { __LINE__, "foo",       "_",         false, ""              },

        { __LINE__, "foo",       "bar",       true,  "foo.bar"       },
        { __LINE__, "foO",       "baR",       true,  "foo.bar"       },
        { __LINE__, "fOO",       "bAR",       true,  "foo.bar"       },
        { __LINE__, "FOO",       "BAR",       true,  "foo.bar"       },

        { __LINE__, "foo.bar",   "baz",       true,  "foo.bar.baz"   },
        { __LINE__, "foo..bar",  "baz",       false, ""              },
        { __LINE__, ".foo",      "bar",       false, ""              },
        { __LINE__, "foo.",      "bar",       false, ""              },

        { __LINE__, "foo",       "bar.baz",   true,  "foo.bar.baz"   },
        { __LINE__, "foo",       "bar..baz",  false, ""              },
        { __LINE__, "foo",       ".bar",      false, ""              },
        { __LINE__, "foo",       "bar.",      true,  "foo.bar."      },
        { __LINE__, "foo",       "bar.baz.",  true,  "foo.bar.baz."  },

        // Accepted forms that are not technically legal according to RFC 1035.
        { __LINE__, "foo-",      "bar",       true,  "foo-.bar"      },
        { __LINE__, "foo",       "-bar",      true,  "foo.-bar"      },
        { __LINE__, "foo-",      "-bar",      true,  "foo-.-bar"     },

        // Also accepted but technically illegal.
        { __LINE__, "foo_",      "bar",       true,  "foo_.bar"      },
        { __LINE__, "foo",       "_bar",      true,  "foo._bar"      },
        { __LINE__, "foo_",      "_bar",      true,  "foo_._bar"     },

        // Also accepted but technically illegal.
        { __LINE__, "foo-.bar",  "baz",       true,  "foo-.bar.baz"  },
        { __LINE__, "foo.-bar",  "baz",       true,  "foo.-bar.baz"  },
        { __LINE__, "foo-.-bar", "baz",       true,  "foo-.-bar.baz" },

        // Also accepted but technically illegal.
        { __LINE__, "foo_.bar",  "baz",       true,  "foo_.bar.baz"  },
        { __LINE__, "foo._bar",  "baz",       true,  "foo._bar.baz"  },
        { __LINE__, "foo_._bar", "baz",       true,  "foo_._bar.baz" },

        // Also accepted but technically illegal.
        { __LINE__, "foo",       "bar-.baz",  true,  "foo.bar-.baz"  },
        { __LINE__, "foo",       "bar.-baz",  true,  "foo.bar.-baz"  },
        { __LINE__, "foo",       "bar-.-baz", true,  "foo.bar-.-baz" },

        // Also accepted but technically illegal.
        { __LINE__, "foo",       "bar_.baz",  true,  "foo.bar_.baz"  },
        { __LINE__, "foo",       "bar._baz",  true,  "foo.bar._baz"  },
        { __LINE__, "foo",       "bar_._baz", true,  "foo.bar_._baz" }
    };
    // clang-format on

    const bsl::size_t k_DATA_COUNT = sizeof(k_DATA) / sizeof(k_DATA[0]);

    for (bsl::size_t i = 0; i < k_DATA_COUNT; ++i) {
        const Data& data = k_DATA[i];

        NTSCFG_TEST_LOG_DEBUG << "Testing line " << data.d_line
                              << ": name = '" << data.d_name << "'"
                              << " domain = '" << data.d_domain << "'"
                              << NTSCFG_TEST_LOG_END;

        ntsa::DomainName domainName;

        const bool valid = domainName.parse(data.d_name, data.d_domain);
        NTSCFG_TEST_EQ(valid, data.d_valid);

        if (valid) {
            NTSCFG_TEST_EQ(domainName.text(), data.d_expectedText);

            ntsa::DomainName reparsed;
            NTSCFG_TEST_TRUE(reparsed.parse(domainName.text()));
            NTSCFG_TEST_EQ(reparsed, domainName);
        }
    }
}

NTSCFG_TEST_FUNCTION(ntsa::DomainNameTest::verifyHashing)
{
    ntsa::DomainName domainName1("one", "example.com");
    ntsa::DomainName domainName2("two", "example.com");

    bsl::unordered_set<ntsa::DomainName> domainNameSet;
    domainNameSet.insert(domainName1);
    domainNameSet.insert(domainName2);

    NTSCFG_TEST_EQ(domainNameSet.size(), 2);
}

}  // close namespace ntsa
}  // close namespace BloombergLP
