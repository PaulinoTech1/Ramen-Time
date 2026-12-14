#pragma once
#include <algorithm>
#include <string>
#include <string_view>
namespace ramen {
// Text presentation policy (autonomous refinement 2026-12-09): a banner
// stays up long enough to read at human speed while playing. Measured
// before: literal banners ran at a median 20 chars/sec and a worst
// 30 chars/sec (about 360 wpm) under fixed 240-tick dwells, so the
// longest boss-intro lines expired before a player could finish them.
// Comfortable reading is about 15-17 chars/sec; the formula budgets a
// 1.5 s reaction/glance allowance plus 3 ticks per visible character
// (20 chars/sec marginal), never below the site's authored floor.
//
// Banner discipline (Living Worcester Phase E2, human review option 2,
// Boss sprint approval 2026-12-14): one surface was doing two jobs,
// glanceable announcement and readable document. Now:
// - A banner page is at most kBannerPageBudget (170) chars including
//   its paging suffix; longer text pages with Confirm (bannerPage).
// - Dwell ceiling is 6 s (360 ticks) per page. Longer-prompts
//   accessibility stretches the ceiling to 9 s, documented as the
//   one generic exception. Player-paced lore pages and the Geno
//   lesson/domain beats are exempt: they advance on Confirm, not on
//   the timer (Session paging state; geno_scene/domain_show).
// - The single banner slot has priorities (BannerPriority): a live
//   banner is replaced only by equal-or-higher priority, lower
//   priority waits in the one pending slot (Session::postBanner).
// - XP pop-ups defer while a banner is live (xpPopupSuppressed), so
//   exploration/fight never stack banner + pop-up card.
inline constexpr int kBannerDwellCeilingTicks=360;      // 6 s
inline constexpr int kBannerDwellCeilingLongerTicks=540; // 9 s, Longer prompts
inline constexpr std::size_t kBannerPageBudget=170;
inline int bannerDwellTicks(std::string_view text,int floorTicks) {
 // Text depth 4: a corrupt floor or a huge string must not pin the
 // surface past the cap or overflow the reading budget; the floor
 // clamps into the authored range and the visible count saturates.
 std::size_t visible=0;
 for(char c:text) if(c!='\n' && visible<200) ++visible;
 const int reading=90+3*static_cast<int>(visible);
 return std::max(std::clamp(floorTicks,0,kBannerDwellCeilingTicks),
                 std::min(kBannerDwellCeilingTicks,reading));
}
// Longer prompts (accessibility depth 5): stretches the glance
// allowance and the per-character budget by half again and raises
// the floor and cap the same way; off is byte-identical above.
inline int bannerDwellTicks(std::string_view text,int floorTicks,bool longerPrompts) {
 if(!longerPrompts) return bannerDwellTicks(text,floorTicks);
 std::size_t visible=0;
 for(char c:text) if(c!='\n' && visible<200) ++visible;
 const int reading=135+5*static_cast<int>(visible);
 return std::max(std::clamp(floorTicks,0,kBannerDwellCeilingTicks)*3/2,
                 std::min(kBannerDwellCeilingLongerTicks,reading));
}
// --- Paging -------------------------------------------------------
// Split text into pages of at most kBannerPageBudget chars including
// the " Confirm: more (i/n)" suffix on non-final pages. Breaks prefer
// sentence ends, then line breaks, then word boundaries; a single
// over-long word hard-cuts. Pure and deterministic: Session stores
// only the page index and re-derives pages from the banner text, so
// display, tests, and TTS (which reads the whole text) agree.
inline std::size_t bannerPageBodyBudget(int page,int pages) {
 if(pages<=1 || page>=pages-1) return kBannerPageBudget;
 // Suffix " Confirm: more (i/n)" with up to 2-digit counts.
 return kBannerPageBudget-24;
}
inline int bannerPageCount(std::string_view text) {
 if(text.size()<=kBannerPageBudget) return 1;
 int pages=1;
 std::size_t at=0;
 while(at<text.size()) {
  const std::size_t budget=bannerPageBodyBudget(pages-1,99);
  if(text.size()-at<=kBannerPageBudget) break;
  std::size_t cut=at+budget;
  // Prefer the last sentence end, then newline, then space in range.
  std::size_t best=std::string_view::npos;
  for(std::size_t i=at+budget/2;i<cut && i+1<text.size();i++)
   if(text[i]=='.' && text[i+1]==' ') best=i+1;
  if(best==std::string_view::npos)
   for(std::size_t i=at+budget/2;i<cut;i++) if(text[i]=='\n') best=i;
  if(best==std::string_view::npos)
   for(std::size_t i=at+budget/2;i<cut;i++) if(text[i]==' ') best=i;
  if(best!=std::string_view::npos) cut=best;
  at=cut;
  while(at<text.size() && (text[at]==' '||text[at]=='\n')) ++at;
  ++pages;
  if(pages>99) break; // corrupt text cannot page forever
 }
 return pages;
}
inline std::string bannerPage(std::string_view text,int page) {
 const int pages=bannerPageCount(text);
 if(pages<=1) return std::string(text);
 page=std::clamp(page,0,pages-1);
 std::size_t at=0;
 for(int p=0;p<page;p++) {
  const std::size_t budget=bannerPageBodyBudget(p,pages);
  std::size_t cut=at+budget;
  std::size_t best=std::string_view::npos;
  for(std::size_t i=at+budget/2;i<cut && i+1<text.size();i++)
   if(text[i]=='.' && text[i+1]==' ') best=i+1;
  if(best==std::string_view::npos)
   for(std::size_t i=at+budget/2;i<cut;i++) if(text[i]=='\n') best=i;
  if(best==std::string_view::npos)
   for(std::size_t i=at+budget/2;i<cut;i++) if(text[i]==' ') best=i;
  if(best!=std::string_view::npos) cut=best;
  at=cut;
  while(at<text.size() && (text[at]==' '||text[at]=='\n')) ++at;
 }
 std::string body;
 if(page>=pages-1) body=std::string(text.substr(at));
 else {
  const std::size_t budget=bannerPageBodyBudget(page,pages);
  std::size_t cut=at+budget;
  std::size_t best=std::string_view::npos;
  for(std::size_t i=at+budget/2;i<cut && i+1<text.size();i++)
   if(text[i]=='.' && text[i+1]==' ') best=i+1;
  if(best==std::string_view::npos)
   for(std::size_t i=at+budget/2;i<cut;i++) if(text[i]=='\n') best=i;
  if(best==std::string_view::npos)
   for(std::size_t i=at+budget/2;i<cut;i++) if(text[i]==' ') best=i;
  if(best!=std::string_view::npos) cut=best;
  body=std::string(text.substr(at,cut-at));
  body+=" Confirm: more ("+std::to_string(page+1)+"/"+std::to_string(pages)+")";
 }
 if(body.size()>kBannerPageBudget) body.resize(kBannerPageBudget);
 return body;
}
// --- Priority -----------------------------------------------------
// Single-slot priority: quest/victory/objective news outranks talk,
// talk outranks arrival/routine, routine outranks churn/callouts.
// Classification is by the banner's own leading words, the same
// convention voice_text uses for speaker lines, so no site needs a
// new argument to be classified; postBanner callers may override.
enum class BannerPriority : int { Low=0, Routine=1, Talk=2, Important=3 };
inline BannerPriority bannerPriorityOf(std::string_view text) {
 auto starts=[&](std::string_view prefix){ return text.rfind(prefix,0)==0; };
 if(starts("Quest complete")||starts("SEAL")||starts("Seal ")||starts("Victory")
    ||starts("LEVEL UP")||starts("The Golden")||starts("Errand complete"))
  return BannerPriority::Important;
 if(starts("Now entering")) return BannerPriority::Routine;
 // Speaker line "NAME: ..." (capitals before the colon) is talk.
 const std::size_t colon=text.find(": ");
 if(colon!=std::string_view::npos && colon>0 && colon<=40) {
  bool speaker=true,letter=false;
  for(std::size_t i=0;i<colon;i++) {
   const char c=text[i];
   if(c>='A'&&c<='Z') letter=true;
   else if(c!=' '&&c!='\''&&c!='.'&&c!='-'&&c!='&'&&c!='('&&c!=')') { speaker=false; break; }
  }
  if(speaker&&letter) return BannerPriority::Talk;
 }
 if(text.find(" joined the party.")!=std::string_view::npos
    ||text.find(" left the party.")!=std::string_view::npos)
  return BannerPriority::Low;
 return BannerPriority::Routine;
}
// A new banner replaces a live one only at equal-or-higher priority;
// otherwise it waits in the pending slot. An expired slot always
// accepts. Equal priority replaces: newest same-class news wins.
inline bool bannerShouldReplace(BannerPriority live,int liveTicks,BannerPriority next) {
 if(liveTicks<=0) return true;
 return static_cast<int>(next)>=static_cast<int>(live);
}
// XP pop-up suppression: no pop-up card while a banner is live. The
// queue defers (start ticks shift) so no award or level-up is lost.
inline bool xpPopupSuppressed(bool bannerLive) { return bannerLive; }
// Estimated speech ticks for a line at the lore reading budget
// (12 chars/sec marginal). TTS completion is decoupled from banner
// dwell by holding the speakable this long from first announcement.
inline int bannerSpeechTicks(std::string_view text) {
 std::size_t visible=0;
 for(char c:text) if(c!='\n' && visible<702) ++visible;
 return 90+5*static_cast<int>(visible);
}
} // namespace ramen
