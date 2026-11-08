// Historical fact registry (Historical Worcester, Part XXVIII).
// One structured record per real-world reference, keeping verified fact
// separate from fictional game lore. Rules enforced here and by tests:
// - Do not fabricate historical facts; do not invent exact dates.
// - Do not treat fictional ramen lore as real Worcester history.
// - Do not store a contemporary operating-status claim as a permanent
//   fact. An entry whose real-world status changes keeps verification
//   Fictionalized or NotAsserted, never SourceVerified, for that claim.
// - The game's Hurricane Betty's is an alternate-universe fictionalized
//   representation. No real recent events are referenced in-game.
#pragma once
#include <array>
#include <cstring>
namespace ramen {
enum class HistoricalVerification { SourceVerified, PeriodOnly, Fictionalized, NotAsserted };
// The in-game slogan for Hurricane Betty's, exact (directive Part V).
// It is a fictional parody, not an authentic past advertisement.
inline constexpr const char* kHurricaneBettysSlogan="SAVING THE WORLD ONE BOWL AT A TIME";
struct HistoricalLandmark {
 const char* id;
 const char* realName;
 const char* fictionalName;
 const char* realLocation;
 const char* period;
 const char* fact;
 const char* fictionalChanges[4];
 int fictionalChangeCount;
 HistoricalVerification verification;
 const char* source;
};
inline constexpr std::array<HistoricalLandmark,16> kHistoricalLandmarks{{
 {"miss_worcester_diner","Miss Worcester Diner","Miss Ramen","302 Southbridge Street, Worcester, Massachusetts","mid_20th_century",
  "Built in 1948 by the Worcester Lunch Car Company as diner #812, delivered June 14, 1948; listed on the National Register of Historic Places in 2003; the company used it as a showroom diner across the street from its factory.",
  {"serves ramen","fictional staff and menu","fictional interior layout","in-game name Miss Ramen"},4,
  HistoricalVerification::SourceVerified,
  "U.S. National Register of Historic Places ref 03001178; Miss Worcester Diner (Wikipedia). Verified 2026-11-07."},
 {"hurricane_bettys","Hurricane Betty's","Hurricane Betty's","350 Southbridge Street, Worcester, Massachusetts","contemporary",
  "Adult entertainment establishment at 350 Southbridge Street. The game's representation is an alternate-universe fictionalization; no current operating status is asserted and no real recent events are referenced.",
  {"fictional slogan SAVING THE WORLD ONE BOWL AT A TIME","unexplained exemption from the ramen rule","fictional staff; no real employees depicted","fictional exterior and interior layout"},4,
  HistoricalVerification::Fictionalized,
  "Address verified via public business listing, 2026-11-07. Operating status deliberately NOT asserted; see docs/historical_worcester.md."},
 // Historical Easter eggs (Historical Worcester M7): small plaques and
 // markers in the existing districts. Every fact below was verified by
 // web search 2026-11-07; the in-game plaque text paraphrases the fact.
 // The Elm Park plaque's own wording claims the first purchase; the
 // honest record is "one of the first" (Hartford's Bushnell Park bought
 // its land earlier the same year), and the fact says so.
 {"smiley_face","Harvey Ball smiley face","Smiley plaque","Worcester, Massachusetts","mid_20th_century",
  "Worcester artist Harvey Ball drew the smiley face in 1963 for the State Mutual Life Assurance Company, to lift staff morale after a merger. The drawing took about ten minutes and he was paid $45; neither Ball nor the company trademarked it.",
  {"condensed placement on a Market plaque","in-game plaque text paraphrases the verified fact"},2,
  HistoricalVerification::SourceVerified,
  "Smithsonian Magazine; Wikipedia (Harvey Ball, Smiley). Verified 2026-11-07."},
 {"howland_valentines","Esther Howland valentines","Valentine plaque","Worcester, Massachusetts","mid_19th_century",
  "Esther Howland of Worcester began making valentines in 1847 after receiving an English valentine; by 1849 she was selling the first commercially produced American valentine cards, earning the title Mother of the American Valentine. Her New England Valentine Company ran until 1881; the American Antiquarian Society in Worcester holds the largest collection of her cards.",
  {"condensed placement on a Market plaque","in-game plaque text paraphrases the verified fact"},2,
  HistoricalVerification::SourceVerified,
  "HISTORY/MediaVillage; American Antiquarian Society. Verified 2026-11-07."},
 {"womens_rights_1850","First National Women's Rights Convention","Convention marker","Brinley Hall, Worcester, Massachusetts","mid_19th_century",
  "The first National Women's Rights Convention met in Brinley Hall, Worcester, on October 23-24, 1850, presided over by Paulina Wright Davis; over 900 people attended the first session. Brinley Hall was torn down in 1895; the site is now the Commerce Building at 340 Main Street.",
  {"condensed placement on a Common marker","in-game marker text paraphrases the verified fact"},2,
  HistoricalVerification::SourceVerified,
  "Massachusetts Historical Society; Wikipedia (National Women's Rights Convention). Verified 2026-11-07."},
 {"burnside_fountain","Burnside Fountain (Turtle Boy)","Fountain plaque","Worcester Common, Worcester, Massachusetts","early_20th_century",
  "The Burnside Fountain, officially Boy with a Turtle and known locally as Turtle Boy, was installed in 1912 from a $5,000 bequest by Harriet F. Burnside in memory of her father Samuel Burnside. The basin was designed by Henry Bacon, later architect of the Lincoln Memorial; the figure was begun by Charles Y. Harvey and finished by Sherry Edmundson Fry. It stood in Central Square until it was moved to Worcester Common in 1969.",
  {"condensed placement beside the statue","in-game plaque text paraphrases the verified fact"},2,
  HistoricalVerification::SourceVerified,
  "Wikipedia (Burnside Fountain). Verified 2026-11-07."},
 {"salisbury_mansion","Salisbury Mansion","Mansion marker","40 Highland Street, Worcester, Massachusetts","colonial",
  "Salisbury Mansion was built in 1772 by merchant Stephen Salisbury as a store and dwelling. Moved from Lincoln Square to 40 Highland Street in 1929 to save it from demolition, it was listed on the National Register of Historic Places in 1975 and opened in 1984 as Worcester's first historic house museum.",
  {"condensed placement on a Portland Street marker","in-game marker text paraphrases the verified fact"},2,
  HistoricalVerification::SourceVerified,
  "Worcester Historical Museum; Wikipedia (Salisbury Mansion and Store). Verified 2026-11-07."},
 {"blackstone_canal","Blackstone Canal","Canal marker","Canal District, Worcester, Massachusetts","early_19th_century",
  "The Blackstone Canal ran 45 miles from Worcester to Providence, built 1824-1828 with 49 granite locks. It cost $750,000, twice its initial estimate, and opened October 7, 1828, when the packet boat Lady Carrington arrived in Worcester, the first vessel to make the trip. The canal climbed 451 feet from Providence tidewater, engineered by Benjamin Wright, chief engineer of the Erie Canal, and Holmes Hutchinson. In Worcester it ran from Thomas Street through downtown, past what is now Union Station, down Harding Street, met Mill Brook, and made The Island near what is now Crompton Park. The boats made two-day trips each way, carrying goods and passengers in 72-foot barges; the canal was built mostly by Irish immigrant labor. It collected its last toll in 1848, one year after the Providence and Worcester Railroad opened; the Massachusetts section was sold to the railroad in 1845 and the waterway was filled in where roads crossed it. Neglected and used as a sewer, the canal was arched over in the 1890s and new roads were built on the canal bed; a portion still flows beneath Harding Street. The buried route still runs under the Canal District.",
  {"condensed placement on a Canal District marker","in-game examine text paraphrases the verified fact"},2,
  HistoricalVerification::SourceVerified,
  "National Park Service NRHP nomination; Rhode Island Historical Society. Verified 2026-11-07. Opening, cost, engineers, Worcester route, working life, and burial verified 2026-11-08: Wikipedia (Blackstone Canal); Worcester Business Journal (Harding Green); Historical Marker Database (The Blackstone Canal: 1828-1848); Clio (Blackstone Canal District of Worcester)."},
 {"triple_deckers","Worcester three-deckers","Three-decker row","Worcester, Massachusetts","late_19th_century",
  "Worcester is the likely origin of the three-decker: three floors of flats on a narrow lot, built 1870-1920 to house immigrant factory workers. Over 6,000 were built in the city and about 4,000 remain; between 1890 and 1900 they were half of all building construction in Worcester.",
  {"condensed placement on a Kelley Square marker","in-game marker text paraphrases the verified fact"},2,
  HistoricalVerification::SourceVerified,
  "Wikipedia (Three-decker); MassLandlords; New England Historical Society. Verified 2026-11-07."},
 {"elm_park","Elm Park","Elm Park marker","Elm Park, Worcester, Massachusetts","mid_19th_century",
  "Elm Park's original 27 acres were deeded to the City of Worcester on March 17 and 20, 1854, by Levi Lincoln and John Hammond for $11,257, one of the first purchases of land for a public park in the United States. The park was added to the National Register of Historic Places in 1970.",
  {"condensed placement on a Common marker","in-game marker text paraphrases the verified fact"},2,
  HistoricalVerification::SourceVerified,
  "City of Worcester; Wikipedia (Elm Park). Verified 2026-11-07."},
 // Worcester Common itself (Historical Worcester M9): the city's oldest
 // public green, examined from the City Hall steps. Every fact below was
 // verified by web search 2026-11-08; the in-game examine text paraphrases
 // the fact. The Common is listed on the National Register of Historic
 // Places; the entry records the green and its civic buildings, not a
 // current operating status.
 {"worcester_common","Worcester Common (City Hall Common)","Worcester Common","Worcester Common, Worcester, Massachusetts","colonial",
  "Worcester Common was established in 1669 as a common open space; originally 20 acres, 4.4 acres remain today, the city's oldest publicly accessible green space, listed on the National Register of Historic Places. On July 14, 1776, Isaiah Thomas read the Declaration of Independence here, the first public reading in New England; a brass star on the sidewalk in front of City Hall marks the spot. City Hall stands on the western end, its cornerstone laid in 1896, on the site of the meeting house built in 1719 where the first town meeting was held in 1722. The reflecting pool along the park's northern boundary was removed and replaced by the Worcester Common Oval, 12,000 square feet of ice first skated on November 30, 2012. The Common holds the Soldiers' Memorial, the World War II Memorial, and the Southeast Asia War Memorial, the most memorials per acre of any Worcester park; the Southwest Asia War Memorial designated in 1993 is the official State monument for the veterans of that war.",
  {"condensed placement on the City Hall steps","in-game examine text paraphrases the verified fact"},2,
  HistoricalVerification::SourceVerified,
  "City of Worcester (City Hall Common); Park Spirit Worcester; Athletic Business. Verified 2026-11-08."},
 // Union Station (Historical Worcester M10): the 1911 railroad station,
 // examined from Portland Street's east side north. Every fact below was
 // verified by web search 2026-11-08; the in-game examine text paraphrases
 // the fact. The street number is deliberately not asserted: sources give
 // 2 Washington Square and 34 Washington Square. The station is listed
 // on the National Register of Historic Places; the entry records the
 // building and its history, not a current operating status. The closure
 // year is deliberately not asserted either: sources disagree (boarded
 // up 1972, closed 1974, abandoned in the 1970s), so the fact says
 // "abandoned in the 1970s".
 {"union_station","Union Station","Union Station","Washington Square, Worcester, Massachusetts","early_20th_century",
  "Union Station opened June 4, 1911, replacing an 1875 station known for its 212-foot clock tower; designed by Philadelphia architects Watson & Huckel in French Renaissance Revival style for the Boston and Albany Railroad, also serving the New York, New Haven and Hartford and Boston and Maine railroads, whose names are engraved in marble above the entrance. Its twin 175-foot towers were removed in 1926 after train vibration weakened them and were rebuilt during the restoration in steel sheathed in fiberglass. The station was abandoned in the 1970s, listed on the National Register of Historic Places in 1980, and restored for $32 million by the Worcester Redevelopment Authority, reopening to passengers in July 2000. The Grand Hall keeps its elliptical stained-glass ceiling, marble floor and columns, and mahogany trim; when completed the station was called the most beautiful building in Massachusetts.",
  {"condensed placement on a Portland Street examine","in-game examine text paraphrases the verified fact"},2,
  HistoricalVerification::SourceVerified,
  "Great American Stations; SAH Archipedia; Wikipedia (Union Station, Worcester, Massachusetts); Lost New England. Verified 2026-11-08."},
 // Mechanics Hall (Historical Worcester M11): the 1857 concert hall,
 // examined from Worcester Common's north-center-east. Every fact below
 // was verified by web search 2026-11-08; the in-game examine text
 // paraphrases the fact. The year of the National Register listing is
 // deliberately not asserted: sources confirm the listing but the year
 // was not verified for this run. The hall is listed on the National
 // Register of Historic Places; the entry records the building and its
 // history, not a current operating status.
 {"mechanics_hall","Mechanics Hall","Mechanics Hall","321 Main Street, Worcester, Massachusetts","antebellum",
  "Mechanics Hall was dedicated March 19, 1857, built by the Worcester County Mechanics Association, founded in 1842; ground was broken in July 1855 and the cornerstone laid September 3, 1855. Designed by architect Elbridge Boyden in Renaissance Revival style, its Great Hall sits on the third floor, its acoustics so clear that audiences heard speakers and music distinctly without amplification; architectural historians have judged it the nation's finest pre-Civil War concert hall. The Hook Organ, built in 1864 by E. & G.G. Hook of Boston, has 52 stops and 3,504 pipes and is the oldest unaltered four-keyboard organ in the Western Hemisphere still at its installation site. The hall drew speakers from Charles Dickens to Susan B. Anthony and performers from Enrico Caruso to Ella Fitzgerald, and has been home to the Worcester Music Festival since 1859, the nation's oldest music festival. It stands at 321 Main Street, was restored in 1977 and reopened December 4, 1977, and is listed on the National Register of Historic Places.",
  {"condensed placement on a Worcester Common examine","in-game examine text paraphrases the verified fact"},2,
  HistoricalVerification::SourceVerified,
  "National Park Service (Teaching with Historic Places); Mechanics Hall (mechanicshall.org); Wikipedia (Mechanics Hall, Worcester, Massachusetts); Worcester Telegram & Gazette. Verified 2026-11-08."},
 // Bancroft Tower (Historical Worcester M13): the 1900 stone memorial
 // tower, examined from Worcester Common's west side center. Every fact below was
 // verified by web search 2026-11-08; the in-game examine text
 // paraphrases the fact. Stephen Salisbury III's death year is
 // deliberately not asserted: sources disagree (1905 vs 1907). The
 // tower is usually closed and opens only for occasional tours, so no
 // current operating status is asserted and the examine is exterior
 // only; no entry is offered. The plaque line in beat 0 is the tower's
 // own public inscription as reproduced in the registry sources.
 {"bancroft_tower","Bancroft Tower","Bancroft Tower","Salisbury Park, Worcester, Massachusetts","early_20th_century",
  "Bancroft Tower was built in 1900 to honor the memory of George Bancroft (1800-1891), historian and statesman, born at the foot of the hill on Salisbury Street; the plaque reads THIS TOWER WAS BUILT IN 1900 TO HONOR THE MEMORY OF GEORGE BANCROFT. It was built by Stephen Salisbury III, a Worcester benefactor, as a memorial to Bancroft, who had been a childhood friend of Salisbury's father; designed by Worcester architects Stephen C. Earle and Clellan W. Fisher (Earle and Fisher) at a cost of about $15,000. The tower stands 56 feet high, built of boulders, cobblestones, and rock-faced granite, looking like a miniature feudal castle. It stands in Salisbury Park atop Prospect Hill on the northwest end of the city, with some of the best views in Worcester; it was one of three stone observation towers built in the city's parks in the late 19th century and is the only one remaining. When Salisbury died the tower was bequeathed to the Worcester Art Museum, which deeded it to the Parks Department in 1912. It was listed on the National Register of Historic Places on March 5, 1980. Bancroft was Secretary of the Navy and founded the U.S. Naval Academy at Annapolis.",
  {"condensed placement on a Worcester Common examine","in-game examine text paraphrases the verified fact"},2,
  HistoricalVerification::SourceVerified,
  "City of Worcester (Salisbury Park); Wikipedia (Bancroft Tower); Worcester Magazine. Verified 2026-11-08."},
 // Green Hill Park (Historical Worcester M14): Worcester's largest
 // park, examined from the Market's center-east. Every fact below was
 // verified by web search 2026-11-08; the in-game examine text
 // paraphrases the fact. The acreage is deliberately under-claimed as
 // "almost 500": sources give 470 acres (City of Worcester), 480 acres
 // (Wikipedia), and 482.4 acres (Park Spirit) for the park today, and
 // 549 acres for the estate at Andrew Green's death, so no single
 // number is asserted. No current operating status is asserted and the
 // examine is exterior only; no entry is offered.
 {"green_hill_park","Green Hill Park","Green Hill Park","Green Hill Park, eastern Worcester, Massachusetts","early_20th_century",
  "Green Hill Park is Worcester's largest municipal park, almost 500 acres of upland in eastern Worcester, atop one of the city's seven main hills. The land was the Green family estate from 1754, when Dr. Thomas Green bought about 180 acres from Thomas Adams; his son Dr. John Green inherited it and built the first family homestead in 1757. Andrew Green was given the land in 1848 and enlarged it into a landscaped estate; in 1857 he became Commissioner of Central Park in New York City. Andrew died in 1903 and left the estate to five nieces and nephews, who sold the parkland to the City of Worcester for $104,900, contributing $50,000 of the price; the land officially became Green Hill Park on December 27, 1905. Green Hill Pond is a 30-acre artificial pond made by damming a brook; the Green Hill Park Shelter, designed by George H. Clemence, was built in 1910-11. The park holds the Massachusetts Vietnam Veterans' Memorial, dedicated in June 2002.",
  {"condensed placement on the Market green","in-game examine text paraphrases the verified fact"},2,
  HistoricalVerification::SourceVerified,
  "City of Worcester (Green Hill Park); Park Spirit Worcester; Wikipedia (Green Hill Park Shelter); Fifty Plus Advocate. Verified 2026-11-08."},
 // American Antiquarian Society (Historical Worcester M14): the 1812
 // learned society and national research library, examined from
 // Norwich Street's north-center. Every fact below was verified by web
 // search 2026-11-08; the in-game examine text paraphrases the fact.
 // The mission line in beat 0 paraphrases the Society's own stated
 // mission as recorded in the registry sources. No current operating
 // status is asserted and the examine is exterior only; no entry is
 // offered.
 {"antiquarian_society","American Antiquarian Society","American Antiquarian Society","185 Salisbury Street, Worcester, Massachusetts","early_19th_century",
  "The American Antiquarian Society was founded October 24, 1812, on the initiative of Isaiah Thomas, a Revolutionary War patriot and Worcester printer; it was the third historical society established in America and the first national in scope. Thomas started the collection with about 8,000 books from his own library and a $20,000 endowment. Worcester was chosen as the Society's permanent home because it was an inland town, safe from attack by the British fleet, then raiding the American coast in the War of 1812. The first library building was erected in 1820 in downtown Worcester; in 1853 the Society moved to a larger building at the corner of Highland Street. The present building, Antiquarian Hall, stands at 185 Salisbury Street on the corner of Park Avenue; designed by Winslow, Bigelow & Wadsworth in Georgian Revival style, it was begun in October 1909 and completed late in 1910, made possible by a $200,000 bequest from Stephen Salisbury, and is a U.S. National Historic Landmark. The library holds more than four million books, pamphlets, newspapers, broadsides, and manuscripts printed through 1876, including more than half of all books and pamphlets published in America before 1821. The Society holds the largest collection of Esther Howland's valentine cards and was awarded the National Humanities Medal in 2013 for safeguarding the American story.",
  {"condensed placement on Norwich Street","in-game examine text paraphrases the verified fact"},2,
  HistoricalVerification::SourceVerified,
  "Wikipedia (American Antiquarian Society); National Park Service NRHP nomination; American Antiquarian Society. Verified 2026-11-08."}
}};
inline constexpr int kHistoricalLandmarkCount=16;
// The ramen rule (Part II): every commercial storefront sells ramen
// except Hurricane Betty's, the sole exempt establishment.
inline bool landmarkExemptFromRamenRule(const char* id) {
 return id!=nullptr && std::strcmp(id,"hurricane_bettys")==0;
}
inline const HistoricalLandmark* historicalLandmarkById(const char* id) {
 if(id==nullptr) return nullptr;
 for(const auto& l:kHistoricalLandmarks) if(std::strcmp(l.id,id)==0) return &l;
 return nullptr;
}
inline bool validHistoricalRegistry() {
 for(int i=0;i<kHistoricalLandmarkCount;i++) {
  const auto& l=kHistoricalLandmarks[static_cast<std::size_t>(i)];
  if(l.id==nullptr || !*l.id || l.realName==nullptr || !*l.realName || l.fictionalName==nullptr || !*l.fictionalName ||
     l.realLocation==nullptr || !*l.realLocation || l.period==nullptr || !*l.period || l.fact==nullptr || !*l.fact ||
     l.source==nullptr || !*l.source || l.fictionalChangeCount<0 || l.fictionalChangeCount>4) return false;
  for(int j=i+1;j<kHistoricalLandmarkCount;j++) if(std::strcmp(l.id,kHistoricalLandmarks[static_cast<std::size_t>(j)].id)==0) return false;
  for(int c=0;c<l.fictionalChangeCount;c++) if(l.fictionalChanges[static_cast<std::size_t>(c)]==nullptr || !*l.fictionalChanges[static_cast<std::size_t>(c)]) return false;
  // No fact may assert a current operating status.
  if(std::strstr(l.fact,"currently operating")!=nullptr || std::strstr(l.fact,"open now")!=nullptr) return false;
 }
 // Miss Ramen's history is source-verified; Betty's status is not.
 const auto* diner=historicalLandmarkById("miss_worcester_diner");
 const auto* bettys=historicalLandmarkById("hurricane_bettys");
 if(diner==nullptr || diner->verification!=HistoricalVerification::SourceVerified) return false;
 if(bettys==nullptr || bettys->verification==HistoricalVerification::SourceVerified) return false;
 if(!landmarkExemptFromRamenRule("hurricane_bettys") || landmarkExemptFromRamenRule("miss_worcester_diner")) return false;
 return true;
}
} // namespace ramen
