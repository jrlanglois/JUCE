/*
  ==============================================================================

   This file is part of the JUCE framework.
   Copyright (c) Raw Material Software Limited

   JUCE is an open source framework subject to commercial or open source
   licensing.

   By downloading, installing, or using the JUCE framework, or combining the
   JUCE framework with any other source code, object code, content or any other
   copyrightable work, you agree to the terms of the JUCE End User Licence
   Agreement, and all incorporated terms including the JUCE Privacy Policy and
   the JUCE Website Terms of Service, as applicable, which will bind you. If you
   do not agree to the terms of these agreements, we will not license the JUCE
   framework to you, and you must discontinue the installation or download
   process and cease use of the JUCE framework.

   JUCE End User Licence Agreement: https://juce.com/legal/juce-9-licence/
   JUCE Privacy Policy: https://juce.com/juce-privacy-policy
   JUCE Website Terms of Service: https://juce.com/juce-website-terms-of-service/

   Or:

   You may also use this code under the terms of the AGPLv3:
   https://www.gnu.org/licenses/agpl-3.0.en.html

   THE JUCE FRAMEWORK IS PROVIDED "AS IS" WITHOUT ANY WARRANTY, AND ALL
   WARRANTIES, WHETHER EXPRESSED OR IMPLIED, INCLUDING WARRANTY OF
   MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE, ARE DISCLAIMED.

  ==============================================================================
*/

namespace juce
{

const StringArray& VorbisComment::getAll()
{
    static const StringArray names { title, version, album, trackNumber, artist, performer, copyright, license,
                                     organisation, description, genre, date, location, contact, isrc, encoder };
    return names;
}

bool VorbisComment::isVorbisComment (StringRef name)
{
    return name.isNotEmpty() && getAll().contains (name, true);
}

namespace detail
{

/** Collects fields with indexed lookups, retaining the first spelling of each key. */
class MetadataAccumulator
{
public:
    explicit MetadataAccumulator (const StringPairArray& initial = {})
        : values (Compare { initial.getIgnoresCase() })
    {
        for (int i = 0; i < initial.size(); ++i)
            values.emplace (initial.getAllKeys()[i], initial.getAllValues()[i]);
    }

    void add (const String& key, const String& value)
    {
        const auto [it, inserted] = values.try_emplace (key, value);

        if (! inserted && value.isNotEmpty())
        {
            if (it->second.isNotEmpty())
                it->second += "; ";

            it->second += value;
        }
    }

    void copyTo (StringPairArray& destination) const
    {
        destination.addMap (std::map<String, String> (values.begin(), values.end()));
    }

private:
    struct Compare
    {
        bool ignoreCase;
        bool operator() (const String& a, const String& b) const
        {
            return (ignoreCase ? a.compareIgnoreCase (b) : a.compare (b)) < 0;
        }
    };

    std::map<String, String, Compare> values;
};

/** Adds a value to a reader's metadata, joining repeated keys with "; ". */
inline void appendMetadataValue (StringPairArray& metadata, const String& key, const String& value)
{
    if (! metadata.containsKey (key))
    {
        metadata.set (key, value);
        return;
    }

    if (value.isEmpty())
        return;

    const auto existing = metadata[key];
    metadata.set (key, existing.isEmpty() ? value : existing + "; " + value);
}

/** The legacy keys, such as OggVorbisAudioFormat::id3title, and the field each one
    corresponds to in each tag family.
*/
struct LegacyMetadataKey
{
    const char* legacy;
    const char* vorbis;
    const char* id3v24;
    const char* id3v23;
    const char* id3v22;
    const char* id3v1;
};

inline constexpr LegacyMetadataKey legacyMetadataKeys[]
{
    { "encoder",        VorbisComment::encoder,     ID3Tags::v23::encoderSettings,  ID3Tags::v23::encoderSettings,  ID3Tags::v22::encoderSettings,  nullptr },
    { "id3title",       VorbisComment::title,       ID3Tags::v23::title,            ID3Tags::v23::title,            ID3Tags::v22::title,            ID3Tags::v1::title },
    { "id3artist",      VorbisComment::artist,      ID3Tags::v23::artist,           ID3Tags::v23::artist,           ID3Tags::v22::artist,           ID3Tags::v1::artist },
    { "id3album",       VorbisComment::album,       ID3Tags::v23::album,            ID3Tags::v23::album,            ID3Tags::v22::album,            ID3Tags::v1::album },
    { "id3comment",     "COMMENT",                  ID3Tags::v23::comment,          ID3Tags::v23::comment,          ID3Tags::v22::comment,          ID3Tags::v1::comment },
    { "id3date",        VorbisComment::date,        ID3Tags::v24::recordingTime,    ID3Tags::v23::year,             ID3Tags::v22::year,             ID3Tags::v1::year },
    { "id3genre",       VorbisComment::genre,       ID3Tags::v23::genre,            ID3Tags::v23::genre,            ID3Tags::v22::genre,            ID3Tags::v1::genre },
    { "id3trackNumber", VorbisComment::trackNumber, ID3Tags::v23::track,            ID3Tags::v23::track,            ID3Tags::v22::track,            ID3Tags::v1::track }
};

/** Copies the first field found for each legacy key into that legacy key. */
template <typename... Members>
void addLegacyMetadataAliases (StringPairArray& metadata, Members... fieldsInPriorityOrder)
{
    for (const auto& keys : legacyMetadataKeys)
    {
        for (const auto* field : { keys.*fieldsInPriorityOrder... })
        {
            if (field != nullptr && metadata.containsKey (field))
            {
                metadata.set (keys.legacy, metadata[field]);
                break;
            }
        }
    }
}

/** Returns the legacy key entry, matched case-sensitively, or nullptr. */
inline const LegacyMetadataKey* findLegacyMetadataKey (const String& key)
{
    for (const auto& keys : legacyMetadataKeys)
        if (key == keys.legacy)
            return &keys;

    return nullptr;
}

/** Returns true if a key other than the excluded one holds a non-empty value under
    the given key.
*/
inline bool hasMetadataValue (const std::unordered_map<String, String>& metadata, StringRef key,
                              bool ignoreCase, const String& excludedKey = {})
{
    for (const auto& [k, v] : metadata)
        if (k != excludedKey && v.isNotEmpty() && (ignoreCase ? k.equalsIgnoreCase (key) : k == key))
            return true;

    return false;
}

//==============================================================================
/** Adds a "NAME=value" Vorbis comment entry of the given length in bytes to a reader's
    metadata. Entries without a name are ignored.
*/
inline void addVorbisComment (MetadataAccumulator& metadata, const char* entry, size_t numBytes)
{
    if (entry == nullptr || numBytes > (size_t) std::numeric_limits<int>::max())
        return;

    const auto text = String::fromUTF8 (entry, (int) numBytes);

    if (const auto separator = text.indexOfChar ('='); separator > 0)
        metadata.add (text.substring (0, separator), text.substring (separator + 1));
}

inline void addVorbisCommentLegacyAliases (StringPairArray& metadata)
{
    addLegacyMetadataAliases (metadata, &LegacyMetadataKey::vorbis);
}

inline bool isValidVorbisCommentName (const String& name)
{
    if (name.isEmpty())
        return false;

    for (const auto c : name)
        if (c < 0x20 || c > 0x7d || c == '=')
            return false;

    return true;
}

/** Returns the field names and values to write as Vorbis comments, sorted by name.

    Legacy keys are written as their Vorbis field unless the map already holds that field.
    Keys that are not valid field names, and empty values, are skipped.
*/
inline std::vector<std::pair<String, String>> getVorbisCommentsToWrite (const std::unordered_map<String, String>& metadata)
{
    std::vector<std::pair<String, String>> result;

    for (const auto& [key, value] : metadata)
    {
        if (value.isEmpty())
            continue;

        if (const auto* legacy = findLegacyMetadataKey (key))
        {
            if (! hasMetadataValue (metadata, legacy->vorbis, true, key))
                result.emplace_back (legacy->vorbis, value);
        }
        else if (isValidVorbisCommentName (key))
        {
            result.emplace_back (key, value);
        }
    }

    std::sort (result.begin(), result.end());
    return result;
}

} // namespace detail
} // namespace juce

//==============================================================================
#if JUCE_UNIT_TESTS

namespace juce
{

class VorbisCommentTests final : public UnitTest
{
public:
    VorbisCommentTests()  : UnitTest ("Vorbis comment tests", UnitTestCategories::audio) {}

    void runTest() override
    {
        beginTest ("Repeated fields are joined, and legacy keys are added");
        {
            StringPairArray metadata;
            detail::MetadataAccumulator fields;

            for (const auto* entry : { "TITLE=Song", "Artist=One", "ARTIST=Two", "ARTIST=", "NOSEPARATOR", "=nameless" })
                detail::addVorbisComment (fields, entry, std::strlen (entry));

            fields.copyTo (metadata);
            detail::addVorbisCommentLegacyAliases (metadata);

            expectEquals (metadata.size(), 4);
            expectEquals (metadata["TITLE"], String ("Song"));
            expectEquals (metadata["ARTIST"], String ("One; Two"));
            expectEquals (metadata["id3title"], String ("Song"));
            expectEquals (metadata["id3artist"], String ("One; Two"));
        }

        beginTest ("Writers map legacy keys, keep custom fields, and skip invalid names");
        {
            const auto comments = detail::getVorbisCommentsToWrite ({ { "id3title",  "Legacy title" },
                                                                      { "id3artist", "Legacy artist" },
                                                                      { "artist",    "Artist" },
                                                                      { "MOOD",      "Calm" },
                                                                      { "BAD=NAME",  "x" },
                                                                      { "EMPTY",     "" } });

            const std::vector<std::pair<String, String>> expected { { "MOOD",  "Calm" },
                                                                    { "TITLE", "Legacy title" },
                                                                    { "artist", "Artist" } };
            expect (comments == expected);
        }

        beginTest ("Indexed fields preserve spelling, repeated values, and existing metadata");
        {
            StringPairArray metadata;
            metadata.set ("Artist", "One");
            detail::MetadataAccumulator fields (metadata);

            for (int i = 0; i < 1000; ++i)
                fields.add ("FIELD" + String (i), String (i));

            fields.add ("ARTIST", "Two");
            fields.add ("artist", "");
            fields.add ("Empty", "");
            fields.copyTo (metadata);
            expectEquals (metadata.size(), 1002);
            expect (metadata.getAllKeys().contains ("Artist"));
            expect (! metadata.getAllKeys().contains ("ARTIST"));
            expectEquals (metadata["artist"], String ("One; Two"));
            expectEquals (metadata["FIELD999"], String ("999"));
            expect (metadata.containsKey ("Empty"));
        }

        const std::unordered_map<String, String> written { { VorbisComment::title, "Title" },
                                                           { VorbisComment::isrc,  "AA6Q72000047" },
                                                           { "id3artist",          "Artist" },
                                                           { "MOOD",               String (CharPointer_UTF8 ("Calm \xe2\x9c\x93")) } };

       #if JUCE_USE_FLAC
        beginTest ("FLAC round trip");
        {
            FlacAudioFormat format;
            checkRoundTrip (format, written, 44100.0, 16);
        }
       #endif

       #if JUCE_USE_OGGVORBIS
        beginTest ("Ogg Vorbis round trip");
        {
            OggVorbisAudioFormat format;
            checkRoundTrip (format, written, 44100.0, 16);
        }
       #endif

       #if JUCE_USE_OPUS
        beginTest ("Opus round trip");
        {
            OpusAudioFormat format;
            checkRoundTrip (format, written, 48000.0, 32);
        }
       #endif
    }

private:
    void checkRoundTrip (AudioFormat& format, const std::unordered_map<String, String>& metadata, double sampleRate, int bits)
    {
        MemoryBlock block;

        {
            std::unique_ptr<OutputStream> out = std::make_unique<MemoryOutputStream> (block, false);
            auto writer = format.createWriterFor (out, AudioFormatWriterOptions{}.withSampleRate (sampleRate)
                                                                                 .withNumChannels (1)
                                                                                 .withBitsPerSample (bits)
                                                                                 .withMetadataValues (metadata));
            expect (writer != nullptr);

            if (writer == nullptr)
                return;

            AudioBuffer<float> silence (1, 4096);
            silence.clear();
            expect (writer->writeFromAudioSampleBuffer (silence, 0, silence.getNumSamples()));
        }

        std::unique_ptr<AudioFormatReader> reader (format.createReaderFor (new MemoryInputStream (block, false), true));
        expect (reader != nullptr);

        if (reader == nullptr)
            return;

        const auto& values = reader->metadataValues;
        expectEquals (values[VorbisComment::title], String ("Title"));
        expectEquals (values[VorbisComment::isrc], String ("AA6Q72000047"));
        expectEquals (values[VorbisComment::artist], String ("Artist"));
        expectEquals (values["MOOD"], metadata.at ("MOOD"));
        expectEquals (values["id3title"], String ("Title"));
        expectEquals (values["id3artist"], String ("Artist"));
    }
};

static VorbisCommentTests vorbisCommentTests;

} // namespace juce

#endif
