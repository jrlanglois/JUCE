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

//==============================================================================
/**
    Officially listed ID3 tag keys.

    Readers that find ID3 tags (MP3, and the "id3 " or "ID3 " chunks of WAV and AIFF
    files) store them in AudioFormatReader::metadataValues as follows:
    - ID3v2 text (T***) and URL (W***) frames use the frame ID as the key.
    - TXXX and WXXX frames use their description as the key.
    - A COMM frame without a description is stored under the COMM key.
    - ID3v1 and ID3v1 enhanced fields use the keys in ID3Tags::v1 and ID3Tags::v1Enhanced.

    If a frame occurs more than once, or holds several values, the values are joined
    with "; ". Binary frames, such as pictures, are not read.

    @see https://id3.org/id3v2.4.0-frames, https://exiftool.org/TagNames/ID3.html

    @tags{Audio}
*/
namespace ID3Tags
{
    /** Returns the ID3v1 keys. */
    JUCE_API const StringArray& getV1();

    /** Returns the ID3v1 enhanced ("TAG+") keys. */
    JUCE_API const StringArray& getV1Enhanced();

    /** Returns the ID3v2.2 frame IDs. */
    JUCE_API const StringArray& getV2dot2();

    /** Returns the ID3v2.3 frame IDs. */
    JUCE_API const StringArray& getV2dot3();

    /** Returns the frame IDs introduced by ID3v2.4. Frames from ID3v2.3 that were
        not removed by ID3v2.4 remain valid in ID3v2.4.
    */
    JUCE_API const StringArray& getV2dot4();

    /** Returns true if the given key is listed in any of the ID3 versions.
        The comparison is case-sensitive.
    */
    JUCE_API bool isID3Tag (StringRef key);

    //==============================================================================
    /** ID3v1 keys. */
    namespace v1
    {
        inline constexpr const char* title      = "Title";
        inline constexpr const char* artist     = "Artist";
        inline constexpr const char* album      = "Album";
        inline constexpr const char* year       = "Year";
        inline constexpr const char* comment    = "Comment";
        inline constexpr const char* track      = "Track";
        inline constexpr const char* genre      = "Genre";      /**< Stored as the numeric genre index. */
    }

    /** ID3v1 enhanced ("TAG+") keys. */
    namespace v1Enhanced
    {
        inline constexpr const char* title2     = "Title2";
        inline constexpr const char* artist2    = "Artist2";
        inline constexpr const char* album2     = "Album2";
        inline constexpr const char* speed      = "Speed";
        inline constexpr const char* startTime  = "StartTime";
        inline constexpr const char* endTime    = "EndTime";
    }

    //==============================================================================
    /** ID3v2.2 frame IDs. */
    namespace v22
    {
        inline constexpr const char* album                      = "TAL";
        inline constexpr const char* albumArtistSortOrder       = "TS2";
        inline constexpr const char* albumSortOrder             = "TSA";
        inline constexpr const char* artist                     = "TP1";
        inline constexpr const char* artistURL                  = "WAR";
        inline constexpr const char* band                       = "TP2";
        inline constexpr const char* beatsPerMinute             = "TBP";
        inline constexpr const char* comment                    = "COM";
        inline constexpr const char* commercialURL              = "WCM";
        inline constexpr const char* compilation                = "TCP";
        inline constexpr const char* composer                   = "TCM";
        inline constexpr const char* composerSortOrder          = "TSC";
        inline constexpr const char* conductor                  = "TP3";
        inline constexpr const char* copyright                  = "TCR";
        inline constexpr const char* copyrightURL               = "WCP";
        inline constexpr const char* date                       = "TDA";
        inline constexpr const char* encodedBy                  = "TEN";
        inline constexpr const char* encoderSettings            = "TSS";
        inline constexpr const char* fileType                   = "TFT";
        inline constexpr const char* fileURL                    = "WAF";
        inline constexpr const char* genre                      = "TCO";
        inline constexpr const char* grouping                   = "TT1";
        inline constexpr const char* initialKey                 = "TKE";
        inline constexpr const char* interpretedBy              = "TP4";
        inline constexpr const char* involvedPeople             = "IPL";
        inline constexpr const char* ISRC                       = "TRC";
        inline constexpr const char* iTunesU                    = "ITU";
        inline constexpr const char* language                   = "TLA";
        inline constexpr const char* length                     = "TLE";
        inline constexpr const char* lyricist                   = "TXT";
        inline constexpr const char* lyrics                     = "ULT";
        inline constexpr const char* media                      = "TMT";
        inline constexpr const char* originalAlbum              = "TOT";
        inline constexpr const char* originalArtist             = "TOA";
        inline constexpr const char* originalFileName           = "TOF";
        inline constexpr const char* originalLyricist           = "TOL";
        inline constexpr const char* originalReleaseYear        = "TOR";
        inline constexpr const char* partOfSet                  = "TPA";
        inline constexpr const char* performerSortOrder         = "TSP";
        inline constexpr const char* picture                    = "PIC";
        inline constexpr const char* playCounter                = "CNT";
        inline constexpr const char* playlistDelay              = "TDY";
        inline constexpr const char* podcast                    = "PCS";
        inline constexpr const char* popularimeter              = "POP";
        inline constexpr const char* publisher                  = "TPB";
        inline constexpr const char* publisherURL               = "WPB";
        inline constexpr const char* recordingDates             = "TRD";
        inline constexpr const char* relativeVolumeAdjustment   = "RVA";
        inline constexpr const char* size                       = "TSI";
        inline constexpr const char* sourceURL                  = "WAS";
        inline constexpr const char* subtitle                   = "TT3";
        inline constexpr const char* synchronisedLyrics         = "SLT";
        inline constexpr const char* time                       = "TIM";
        inline constexpr const char* title                      = "TT2";
        inline constexpr const char* titleSortOrder             = "TST";
        inline constexpr const char* track                      = "TRK";
        inline constexpr const char* userDefinedText            = "TXX";
        inline constexpr const char* userDefinedURL             = "WXX";
        inline constexpr const char* year                       = "TYE";
    }

    //==============================================================================
    /** ID3v2.3 frame IDs. */
    namespace v23
    {
        inline constexpr const char* album                      = "TALB";
        inline constexpr const char* albumArtistSortOrder       = "TSO2";
        inline constexpr const char* albumSortOrder             = "XSOA";
        inline constexpr const char* artist                     = "TPE1";
        inline constexpr const char* artistURL                  = "WOAR";
        inline constexpr const char* band                       = "TPE2";
        inline constexpr const char* beatsPerMinute             = "TBPM";
        inline constexpr const char* comment                    = "COMM";
        inline constexpr const char* commercialURL              = "WCOM";
        inline constexpr const char* compilation                = "TCMP";
        inline constexpr const char* composer                   = "TCOM";
        inline constexpr const char* composerSortOrder          = "TSOC";
        inline constexpr const char* conductor                  = "TPE3";
        inline constexpr const char* copyright                  = "TCOP";
        inline constexpr const char* copyrightURL               = "WCOP";
        inline constexpr const char* date                       = "TDAT";
        inline constexpr const char* encodedBy                  = "TENC";
        inline constexpr const char* encoderSettings            = "TSSE";
        inline constexpr const char* fileOwner                  = "TOWN";
        inline constexpr const char* fileType                   = "TFLT";
        inline constexpr const char* fileURL                    = "WOAF";
        inline constexpr const char* genre                      = "TCON";
        inline constexpr const char* grouping                   = "TIT1";
        inline constexpr const char* initialKey                 = "TKEY";
        inline constexpr const char* internetRadioStationName   = "TRSN";
        inline constexpr const char* internetRadioStationOwner  = "TRSO";
        inline constexpr const char* internetRadioStationURL    = "WORS";
        inline constexpr const char* interpretedBy              = "TPE4";
        inline constexpr const char* involvedPeople             = "IPLS";
        inline constexpr const char* ISRC                       = "TSRC";
        inline constexpr const char* iTunesU                    = "ITNU";
        inline constexpr const char* language                   = "TLAN";
        inline constexpr const char* length                     = "TLEN";
        inline constexpr const char* lyricist                   = "TEXT";
        inline constexpr const char* lyrics                     = "USLT";
        inline constexpr const char* media                      = "TMED";
        inline constexpr const char* musicCDIdentifier          = "MCDI";
        inline constexpr const char* olympusDSS                 = "XOLY";
        inline constexpr const char* originalAlbum              = "TOAL";
        inline constexpr const char* originalArtist             = "TOPE";
        inline constexpr const char* originalFileName           = "TOFN";
        inline constexpr const char* originalLyricist           = "TOLY";
        inline constexpr const char* originalReleaseTime        = "XDOR";
        inline constexpr const char* originalReleaseYear        = "TORY";
        inline constexpr const char* ownership                  = "OWNE";
        inline constexpr const char* partOfSet                  = "TPOS";
        inline constexpr const char* paymentURL                 = "WPAY";
        inline constexpr const char* performerSortOrder         = "XSOP";
        inline constexpr const char* picture                    = "APIC";
        inline constexpr const char* playCounter                = "PCNT";
        inline constexpr const char* playlistDelay              = "TDLY";
        inline constexpr const char* podcast                    = "PCST";
        inline constexpr const char* podcastCategory            = "TCAT";
        inline constexpr const char* podcastDescription         = "TDES";
        inline constexpr const char* podcastID                  = "TGID";
        inline constexpr const char* podcastKeywords            = "TKWD";
        inline constexpr const char* podcastURL                 = "WFED";
        inline constexpr const char* popularimeter              = "POPM";
        inline constexpr const char* privateInfo                = "PRIV";
        inline constexpr const char* publisher                  = "TPUB";
        inline constexpr const char* publisherURL               = "WPUB";
        inline constexpr const char* recordingDates             = "TRDA";
        inline constexpr const char* size                       = "TSIZ";
        inline constexpr const char* sourceURL                  = "WOAS";
        inline constexpr const char* subtitle                   = "TIT3";
        inline constexpr const char* synchronisedLyrics         = "SYLT";
        inline constexpr const char* termsOfUse                 = "USER";
        inline constexpr const char* time                       = "TIME";
        inline constexpr const char* title                      = "TIT2";
        inline constexpr const char* titleSortOrder             = "XSOT";
        inline constexpr const char* track                      = "TRCK";
        inline constexpr const char* userDefinedText            = "TXXX";
        inline constexpr const char* userDefinedURL             = "WXXX";
        inline constexpr const char* year                       = "TYER";
    }

    //==============================================================================
    /** Frame IDs introduced by ID3v2.4. */
    namespace v24
    {
        inline constexpr const char* albumSortOrder             = "TSOA";
        inline constexpr const char* encodingTime               = "TDEN";
        inline constexpr const char* involvedPeople             = "TIPL";
        inline constexpr const char* mood                       = "TMOO";
        inline constexpr const char* musicianCredits            = "TMCL";
        inline constexpr const char* originalReleaseTime        = "TDOR";
        inline constexpr const char* performerSortOrder         = "TSOP";
        inline constexpr const char* producedNotice             = "TPRO";
        inline constexpr const char* recordingTime              = "TDRC";
        inline constexpr const char* relativeVolumeAdjustment   = "RVA2";
        inline constexpr const char* releaseTime                = "TDRL";
        inline constexpr const char* setSubtitle                = "TSST";
        inline constexpr const char* taggingTime                = "TDTG";
        inline constexpr const char* titleSortOrder             = "TSOT";
    }
}

} // namespace juce
