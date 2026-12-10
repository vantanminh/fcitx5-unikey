/*
 * SPDX-FileCopyrightText: 2021-2021 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 */
#include "testdir.h"
#include "testfrontend_public.h"
#include <deque>
#include <fcitx-config/rawconfig.h>
#include <fcitx-utils/capabilityflags.h>
#include <fcitx-utils/event.h>
#include <fcitx-utils/eventdispatcher.h>
#include <fcitx-utils/key.h>
#include <fcitx-utils/keysym.h>
#include <fcitx-utils/log.h>
#include <fcitx-utils/macros.h>
#include <fcitx-utils/standardpaths.h>
#include <fcitx-utils/testing.h>
#include <fcitx-utils/utf8.h>
#include <fcitx/addonmanager.h>
#include <fcitx/inputcontext.h>
#include <fcitx/inputcontextmanager.h>
#include <fcitx/inputmethodgroup.h>
#include <fcitx/inputmethodmanager.h>
#include <fcitx/inputpanel.h>
#include <fcitx/instance.h>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

using namespace fcitx;

namespace {

std::map<std::string, std::string> expectedTelexData{
    {"a", "a"},
    {"aa", "â"},
    {"aaa", "aa"},
    {"aac", "âc"},
    //{"aacf", "ầc"},
    //{"aacff", "âcf"},
    {"aacj", "ậc"},
    {"aacjj", "âcj"},
    //{"aacr", "ẩc"},
    //{"aacrr", "âcr"},
    {"aacs", "ấc"},
    {"aacss", "âcs"},
    //{"aacx", "ẫc"},
    //{"aacxx", "âcx"},
    {"aaf", "ầ"},
    {"aaff", "âf"},
    {"aaj", "ậ"},
    {"aajj", "âj"},
    {"aam", "âm"},
    {"aamf", "ầm"},
    {"aamff", "âmf"},
    {"aamj", "ậm"},
    {"aamjj", "âmj"},
    {"aamr", "ẩm"},
    {"aamrr", "âmr"},
    {"aams", "ấm"},
    {"aamss", "âms"},
    {"aamx", "ẫm"},
    {"aamxx", "âmx"},
    {"aan", "ân"},
    {"aanf", "ần"},
    {"aanff", "ânf"},
    {"aang", "âng"},
    {"aangf", "ầng"},
    {"aangff", "ângf"},
    {"aangj", "ậng"},
    {"aangjj", "ângj"},
    {"aangr", "ẩng"},
    {"aangrr", "ângr"},
    {"aangs", "ấng"},
    {"aangss", "ângs"},
    {"aangx", "ẫng"},
    {"aangxx", "ângx"},
    {"aanj", "ận"},
    {"aanjj", "ânj"},
    {"aanr", "ẩn"},
    {"aanrr", "ânr"},
    {"aans", "ấn"},
    {"aanss", "âns"},
    {"aanx", "ẫn"},
    {"aanxx", "ânx"},
    {"aap", "âp"},
    //{"aapf", "ầp"},
    //{"aapff", "âpf"},
    {"aapj", "ập"},
    {"aapjj", "âpj"},
    //{"aapr", "ẩp"},
    //{"aaprr", "âpr"},
    {"aaps", "ấp"},
    {"aapss", "âps"},
    //{"aapx", "ẫp"},
    //{"aapxx", "âpx"},
    {"aar", "ẩ"},
    {"aarr", "âr"},
    {"aas", "ấ"},
    {"aass", "âs"},
    {"aat", "ât"},
    //{"aatf", "ầt"},
    //{"aatff", "âtf"},
    {"aatj", "ật"},
    {"aatjj", "âtj"},
    //{"aatr", "ẩt"},
    //{"aatrr", "âtr"},
    {"aats", "ất"},
    {"aatss", "âts"},
    //{"aatx", "ẫt"},
    //{"aatxx", "âtx"},
    {"aau", "âu"},
    {"aauf", "ầu"},
    {"aauff", "âuf"},
    {"aauj", "ậu"},
    {"aaujj", "âuj"},
    {"aaur", "ẩu"},
    {"aaurr", "âur"},
    {"aaus", "ấu"},
    {"aauss", "âus"},
    {"aaux", "ẫu"},
    {"aauxx", "âux"},
    {"aax", "ẫ"},
    {"aaxx", "âx"},
    {"aay", "ây"},
    {"aayf", "ầy"},
    {"aayff", "âyf"},
    {"aayj", "ậy"},
    {"aayjj", "âyj"},
    {"aayr", "ẩy"},
    {"aayrr", "âyr"},
    {"aays", "ấy"},
    {"aayss", "âys"},
    {"aayx", "ẫy"},
    {"aayxx", "âyx"},
    {"ac", "ac"},
    //{"acf", "àc"},
    //{"acff", "acf"},
    {"ach", "ach"},
    //{"achf", "àch"},
    //{"achff", "achf"},
    {"achj", "ạch"},
    {"achjj", "achj"},
    //{"achr", "ảch"},
    //{"achrr", "achr"},
    {"achs", "ách"},
    {"achss", "achs"},
    //{"achx", "ãch"},
    //{"achxx", "achx"},
    {"acj", "ạc"},
    {"acjj", "acj"},
    //{"acr", "ảc"},
    //{"acrr", "acr"},
    {"acs", "ác"},
    {"acss", "acs"},
    //{"acx", "ãc"},
    //{"acxx", "acx"},
    {"af", "à"},
    {"aff", "af"},
    {"ai", "ai"},
    {"aif", "ài"},
    {"aiff", "aif"},
    {"aij", "ại"},
    {"aijj", "aij"},
    {"air", "ải"},
    {"airr", "air"},
    {"ais", "ái"},
    {"aiss", "ais"},
    {"aix", "ãi"},
    {"aixx", "aix"},
    {"aj", "ạ"},
    {"ajj", "aj"},
    {"am", "am"},
    {"amf", "àm"},
    {"amff", "amf"},
    {"amj", "ạm"},
    {"amjj", "amj"},
    {"amr", "ảm"},
    {"amrr", "amr"},
    {"ams", "ám"},
    {"amss", "ams"},
    {"amx", "ãm"},
    {"amxx", "amx"},
    {"an", "an"},
    {"anf", "àn"},
    {"anff", "anf"},
    {"ang", "ang"},
    {"angf", "àng"},
    {"angff", "angf"},
    {"angj", "ạng"},
    {"angjj", "angj"},
    {"angr", "ảng"},
    {"angrr", "angr"},
    {"angs", "áng"},
    {"angss", "angs"},
    {"angx", "ãng"},
    {"angxx", "angx"},
    {"anh", "anh"},
    {"anhf", "ành"},
    {"anhff", "anhf"},
    {"anhj", "ạnh"},
    {"anhjj", "anhj"},
    {"anhr", "ảnh"},
    {"anhrr", "anhr"},
    {"anhs", "ánh"},
    {"anhss", "anhs"},
    {"anhx", "ãnh"},
    {"anhxx", "anhx"},
    {"anj", "ạn"},
    {"anjj", "anj"},
    {"anr", "ản"},
    {"anrr", "anr"},
    {"ans", "án"},
    {"anss", "ans"},
    {"anx", "ãn"},
    {"anxx", "anx"},
    {"ao", "ao"},
    {"aof", "ào"},
    {"aoff", "aof"},
    {"aoj", "ạo"},
    {"aojj", "aoj"},
    {"aor", "ảo"},
    {"aorr", "aor"},
    {"aos", "áo"},
    {"aoss", "aos"},
    {"aox", "ão"},
    {"aoxx", "aox"},
    {"ap", "ap"},
    //{"apf", "àp"},
    //{"apff", "apf"},
    {"apj", "ạp"},
    {"apjj", "apj"},
    //{"apr", "ảp"},
    //{"aprr", "apr"},
    {"aps", "áp"},
    {"apss", "aps"},
    //{"apx", "ãp"},
    //{"apxx", "apx"},
    {"ar", "ả"},
    {"arr", "ar"},
    {"as", "á"},
    {"ass", "as"},
    {"at", "at"},
    //{"atf", "àt"},
    //{"atff", "atf"},
    {"atj", "ạt"},
    {"atjj", "atj"},
    //{"atr", "ảt"},
    //{"atrr", "atr"},
    {"ats", "át"},
    {"atss", "ats"},
    //{"atx", "ãt"},
    //{"atxx", "atx"},
    {"au", "au"},
    {"auf", "àu"},
    {"auff", "auf"},
    {"auj", "ạu"},
    {"aujj", "auj"},
    {"aur", "ảu"},
    {"aurr", "aur"},
    {"aus", "áu"},
    {"auss", "aus"},
    {"aux", "ãu"},
    {"auxx", "aux"},
    {"aw", "ă"},
    {"awc", "ăc"},
    //{"awcf", "ằc"},
    //{"awcff", "ăcf"},
    {"awcj", "ặc"},
    {"awcjj", "ăcj"},
    //{"awcr", "ẳc"},
    //{"awcrr", "ăcr"},
    {"awcs", "ắc"},
    {"awcss", "ăcs"},
    //{"awcx", "ẵc"},
    //{"awcxx", "ăcx"},
    {"awf", "ằ"},
    {"awff", "ăf"},
    {"awj", "ặ"},
    {"awjj", "ăj"},
    {"awm", "ăm"},
    {"awmf", "ằm"},
    {"awmff", "ămf"},
    {"awmj", "ặm"},
    {"awmjj", "ămj"},
    {"awmr", "ẳm"},
    {"awmrr", "ămr"},
    {"awms", "ắm"},
    {"awmss", "ăms"},
    {"awmx", "ẵm"},
    {"awmxx", "ămx"},
    {"awn", "ăn"},
    {"awnf", "ằn"},
    {"awnff", "ănf"},
    {"awng", "ăng"},
    {"awngf", "ằng"},
    {"awngff", "ăngf"},
    {"awngj", "ặng"},
    {"awngjj", "ăngj"},
    {"awngr", "ẳng"},
    {"awngrr", "ăngr"},
    {"awngs", "ắng"},
    {"awngss", "ăngs"},
    {"awngx", "ẵng"},
    {"awngxx", "ăngx"},
    {"awnj", "ặn"},
    {"awnjj", "ănj"},
    {"awnr", "ẳn"},
    {"awnrr", "ănr"},
    {"awns", "ắn"},
    {"awnss", "ăns"},
    {"awnx", "ẵn"},
    {"awnxx", "ănx"},
    {"awp", "ăp"},
    //{"awpf", "ằp"},
    //{"awpff", "ăpf"},
    {"awpj", "ặp"},
    {"awpjj", "ăpj"},
    //{"awpr", "ẳp"},
    //{"awprr", "ăpr"},
    {"awps", "ắp"},
    {"awpss", "ăps"},
    //{"awpx", "ẵp"},
    //{"awpxx", "ăpx"},
    {"awr", "ẳ"},
    {"awrr", "ăr"},
    {"aws", "ắ"},
    {"awss", "ăs"},
    {"awt", "ăt"},
    //{"awtf", "ằt"},
    //{"awtff", "ătf"},
    {"awtj", "ặt"},
    {"awtjj", "ătj"},
    //{"awtr", "ẳt"},
    //{"awtrr", "ătr"},
    {"awts", "ắt"},
    {"awtss", "ăts"},
    //{"awtx", "ẵt"},
    //{"awtxx", "ătx"},
    {"aww", "aw"},
    {"awx", "ẵ"},
    {"awxx", "ăx"},
    {"ax", "ã"},
    {"axx", "ax"},
    {"ay", "ay"},
    {"ayf", "ày"},
    {"ayff", "ayf"},
    {"ayj", "ạy"},
    {"ayjj", "ayj"},
    {"ayr", "ảy"},
    {"ayrr", "ayr"},
    {"ays", "áy"},
    {"ayss", "ays"},
    {"ayx", "ãy"},
    {"ayxx", "ayx"},
    {"d", "d"},
    {"dd", "đ"},
    {"ddd", "dd"},
    {"e", "e"},
    {"ec", "ec"},
    //{"ecf", "èc"},
    //{"ecff", "ecf"},
    {"ecj", "ẹc"},
    {"ecjj", "ecj"},
    //{"ecr", "ẻc"},
    //{"ecrr", "ecr"},
    {"ecs", "éc"},
    {"ecss", "ecs"},
    //{"ecx", "ẽc"},
    //{"ecxx", "ecx"},
    {"ee", "ê"},
    {"eec", "êc"},
    //{"eecf", "ềc"},
    //{"eecff", "êcf"},
    {"eech", "êch"},
    //{"eechf", "ềch"},
    //{"eechff", "êchf"},
    {"eechj", "ệch"},
    {"eechjj", "êchj"},
    //{"eechr", "ểch"},
    //{"eechrr", "êchr"},
    {"eechs", "ếch"},
    {"eechss", "êchs"},
    //{"eechx", "ễch"},
    //{"eechxx", "êchx"},
    {"eecj", "ệc"},
    {"eecjj", "êcj"},
    //{"eecr", "ểc"},
    //{"eecrr", "êcr"},
    {"eecs", "ếc"},
    {"eecss", "êcs"},
    //{"eecx", "ễc"},
    //{"eecxx", "êcx"},
    {"eee", "ee"},
    {"eef", "ề"},
    {"eeff", "êf"},
    {"eej", "ệ"},
    {"eejj", "êj"},
    {"eem", "êm"},
    {"eemf", "ềm"},
    {"eemff", "êmf"},
    {"eemj", "ệm"},
    {"eemjj", "êmj"},
    {"eemr", "ểm"},
    {"eemrr", "êmr"},
    {"eems", "ếm"},
    {"eemss", "êms"},
    {"eemx", "ễm"},
    {"eemxx", "êmx"},
    {"een", "ên"},
    {"eenf", "ền"},
    {"eenff", "ênf"},
    {"eeng", "êng"},
    //{"eengf", "ềng"},
    //{"eengff", "êngf"},
    //{"eengj", "ệng"},
    //{"eengjj", "êngj"},
    //{"eengr", "ểng"},
    //{"eengrr", "êngr"},
    //{"eengs", "ếng"},
    //{"eengss", "êngs"},
    //{"eengx", "ễng"},
    //{"eengxx", "êngx"},
    {"eenh", "ênh"},
    {"eenhf", "ềnh"},
    {"eenhff", "ênhf"},
    {"eenhj", "ệnh"},
    {"eenhjj", "ênhj"},
    {"eenhr", "ểnh"},
    {"eenhrr", "ênhr"},
    {"eenhs", "ếnh"},
    {"eenhss", "ênhs"},
    {"eenhx", "ễnh"},
    {"eenhxx", "ênhx"},
    {"eenj", "ện"},
    {"eenjj", "ênj"},
    {"eenr", "ển"},
    {"eenrr", "ênr"},
    {"eens", "ến"},
    {"eenss", "êns"},
    {"eenx", "ễn"},
    {"eenxx", "ênx"},
    {"eep", "êp"},
    //{"eepf", "ềp"},
    //{"eepff", "êpf"},
    {"eepj", "ệp"},
    {"eepjj", "êpj"},
    //{"eepr", "ểp"},
    //{"eeprr", "êpr"},
    {"eeps", "ếp"},
    {"eepss", "êps"},
    //{"eepx", "ễp"},
    //{"eepxx", "êpx"},
    {"eer", "ể"},
    {"eerr", "êr"},
    {"ees", "ế"},
    {"eess", "ês"},
    {"eet", "êt"},
    //{"eetf", "ềt"},
    //{"eetff", "êtf"},
    {"eetj", "ệt"},
    {"eetjj", "êtj"},
    //{"eetr", "ểt"},
    //{"eetrr", "êtr"},
    {"eets", "ết"},
    {"eetss", "êts"},
    //{"eetx", "ễt"},
    //{"eetxx", "êtx"},
    {"eeu", "êu"},
    {"eeuf", "ều"},
    {"eeuff", "êuf"},
    {"eeuj", "ệu"},
    {"eeujj", "êuj"},
    {"eeur", "ểu"},
    {"eeurr", "êur"},
    {"eeus", "ếu"},
    {"eeuss", "êus"},
    {"eeux", "ễu"},
    {"eeuxx", "êux"},
    {"eex", "ễ"},
    {"eexx", "êx"},
    {"ef", "è"},
    {"eff", "ef"},
    {"ej", "ẹ"},
    {"ejj", "ej"},
    {"em", "em"},
    {"emf", "èm"},
    {"emff", "emf"},
    {"emj", "ẹm"},
    {"emjj", "emj"},
    {"emr", "ẻm"},
    {"emrr", "emr"},
    {"ems", "ém"},
    {"emss", "ems"},
    {"emx", "ẽm"},
    {"emxx", "emx"},
    {"en", "en"},
    {"enf", "èn"},
    {"enff", "enf"},
    {"eng", "eng"},
    {"engf", "èng"},
    {"engff", "engf"},
    {"engj", "ẹng"},
    {"engjj", "engj"},
    {"engr", "ẻng"},
    {"engrr", "engr"},
    {"engs", "éng"},
    {"engss", "engs"},
    {"engx", "ẽng"},
    {"engxx", "engx"},
    {"enj", "ẹn"},
    {"enjj", "enj"},
    {"enr", "ẻn"},
    {"enrr", "enr"},
    {"ens", "én"},
    {"enss", "ens"},
    {"enx", "ẽn"},
    {"enxx", "enx"},
    {"eo", "eo"},
    {"eof", "èo"},
    {"eoff", "eof"},
    {"eoj", "ẹo"},
    {"eojj", "eoj"},
    {"eor", "ẻo"},
    {"eorr", "eor"},
    {"eos", "éo"},
    {"eoss", "eos"},
    {"eox", "ẽo"},
    {"eoxx", "eox"},
    {"ep", "ep"},
    //{"epf", "èp"},
    //{"epff", "epf"},
    {"epj", "ẹp"},
    {"epjj", "epj"},
    //{"epr", "ẻp"},
    //{"eprr", "epr"},
    {"eps", "ép"},
    {"epss", "eps"},
    //{"epx", "ẽp"},
    //{"epxx", "epx"},
    {"er", "ẻ"},
    {"err", "er"},
    {"es", "é"},
    {"ess", "es"},
    {"et", "et"},
    //{"etf", "èt"},
    //{"etff", "etf"},
    {"etj", "ẹt"},
    {"etjj", "etj"},
    //{"etr", "ẻt"},
    //{"etrr", "etr"},
    {"ets", "ét"},
    {"etss", "ets"},
    //{"etx", "ẽt"},
    //{"etxx", "etx"},
    {"ex", "ẽ"},
    {"exx", "ex"},
    {"i", "i"},
    {"ia", "ia"},
    {"iaf", "ìa"},
    {"iaff", "iaf"},
    {"iaj", "ịa"},
    {"iajj", "iaj"},
    {"iar", "ỉa"},
    {"iarr", "iar"},
    {"ias", "ía"},
    {"iass", "ias"},
    {"iax", "ĩa"},
    {"iaxx", "iax"},
    {"ic", "ic"},
    {"ich", "ich"},
    //{"ichf", "ìch"},
    //{"ichff", "ichf"},
    {"ichj", "ịch"},
    {"ichjj", "ichj"},
    //{"ichr", "ỉch"},
    //{"ichrr", "ichr"},
    {"ichs", "ích"},
    {"ichss", "ichs"},
    //{"ichx", "ĩch"},
    //{"ichxx", "ichx"},
    {"if", "ì"},
    {"iff", "if"},
    {"ij", "ị"},
    {"ijj", "ij"},
    {"im", "im"},
    {"imf", "ìm"},
    {"imff", "imf"},
    {"imj", "ịm"},
    {"imjj", "imj"},
    {"imr", "ỉm"},
    {"imrr", "imr"},
    {"ims", "ím"},
    {"imss", "ims"},
    {"imx", "ĩm"},
    {"imxx", "imx"},
    {"in", "in"},
    {"inf", "ìn"},
    {"inff", "inf"},
    {"inh", "inh"},
    {"inhf", "ình"},
    {"inhff", "inhf"},
    {"inhj", "ịnh"},
    {"inhjj", "inhj"},
    {"inhr", "ỉnh"},
    {"inhrr", "inhr"},
    {"inhs", "ính"},
    {"inhss", "inhs"},
    {"inhx", "ĩnh"},
    {"inhxx", "inhx"},
    {"inj", "ịn"},
    {"injj", "inj"},
    {"inr", "ỉn"},
    {"inrr", "inr"},
    {"ins", "ín"},
    {"inss", "ins"},
    {"inx", "ĩn"},
    {"inxx", "inx"},
    {"ip", "ip"},
    //{"ipf", "ìp"},
    //{"ipff", "ipf"},
    {"ipj", "ịp"},
    {"ipjj", "ipj"},
    //{"ipr", "ỉp"},
    //{"iprr", "ipr"},
    {"ips", "íp"},
    {"ipss", "ips"},
    //{"ipx", "ĩp"},
    //{"ipxx", "ipx"},
    {"ir", "ỉ"},
    {"irr", "ir"},
    {"is", "í"},
    {"iss", "is"},
    {"it", "it"},
    //{"itf", "ìt"},
    //{"itff", "itf"},
    {"itj", "ịt"},
    {"itjj", "itj"},
    //{"itr", "ỉt"},
    //{"itrr", "itr"},
    {"its", "ít"},
    {"itss", "its"},
    // {"itx", "ĩt"},
    // {"itxx", "itx"},
    {"iu", "iu"},
    {"iuf", "ìu"},
    {"iuff", "iuf"},
    {"iuj", "ịu"},
    {"iujj", "iuj"},
    {"iur", "ỉu"},
    {"iurr", "iur"},
    {"ius", "íu"},
    {"iuss", "ius"},
    {"iux", "ĩu"},
    {"iuxx", "iux"},
    {"ix", "ĩ"},
    {"ixx", "ix"},
    {"huwou", "hươu"},
    {"o", "o"},
    {"oc", "oc"},
    // {"ocf", "òc"},
    // {"ocff", "ocf"},
    {"ocj", "ọc"},
    {"ocjj", "ocj"},
    // {"ocr", "ỏc"},
    // {"ocrr", "ocr"},
    {"ocs", "óc"},
    {"ocss", "ocs"},
    // {"ocx", "õc"},
    // {"ocxx", "ocx"},
    {"of", "ò"},
    {"off", "of"},
    {"oi", "oi"},
    {"oif", "òi"},
    {"oiff", "oif"},
    {"oij", "ọi"},
    {"oijj", "oij"},
    {"oir", "ỏi"},
    {"oirr", "oir"},
    {"ois", "ói"},
    {"oiss", "ois"},
    {"oix", "õi"},
    {"oixx", "oix"},
    {"oj", "ọ"},
    {"ojj", "oj"},
    {"om", "om"},
    {"omf", "òm"},
    {"omff", "omf"},
    {"omj", "ọm"},
    {"omjj", "omj"},
    {"omr", "ỏm"},
    {"omrr", "omr"},
    {"oms", "óm"},
    {"omss", "oms"},
    {"omx", "õm"},
    {"omxx", "omx"},
    {"on", "on"},
    {"onf", "òn"},
    {"onff", "onf"},
    {"ong", "ong"},
    {"ongf", "òng"},
    {"ongff", "ongf"},
    {"ongj", "ọng"},
    {"ongjj", "ongj"},
    {"ongr", "ỏng"},
    {"ongrr", "ongr"},
    {"ongs", "óng"},
    {"ongss", "ongs"},
    {"ongx", "õng"},
    {"ongxx", "ongx"},
    {"onj", "ọn"},
    {"onjj", "onj"},
    {"onr", "ỏn"},
    {"onrr", "onr"},
    {"ons", "ón"},
    {"onss", "ons"},
    {"onx", "õn"},
    {"onxx", "onx"},
    {"oo", "ô"},
    {"ooc", "ôc"},
    // {"oocf", "ồc"},
    // {"oocff", "ôcf"},
    {"oocj", "ộc"},
    {"oocjj", "ôcj"},
    // {"oocr", "ổc"},
    // {"oocrr", "ôcr"},
    {"oocs", "ốc"},
    {"oocss", "ôcs"},
    // {"oocx", "ỗc"},
    // {"oocxx", "ôcx"},
    {"oof", "ồ"},
    {"ooff", "ôf"},
    {"ooi", "ôi"},
    {"ooif", "ồi"},
    {"ooiff", "ôif"},
    {"ooij", "ội"},
    {"ooijj", "ôij"},
    {"ooir", "ổi"},
    {"ooirr", "ôir"},
    {"oois", "ối"},
    {"ooiss", "ôis"},
    {"ooix", "ỗi"},
    {"ooixx", "ôix"},
    {"ooj", "ộ"},
    {"oojj", "ôj"},
    {"oom", "ôm"},
    {"oomf", "ồm"},
    {"oomff", "ômf"},
    {"oomj", "ộm"},
    {"oomjj", "ômj"},
    {"oomr", "ổm"},
    {"oomrr", "ômr"},
    {"ooms", "ốm"},
    {"oomss", "ôms"},
    {"oomx", "ỗm"},
    {"oomxx", "ômx"},
    {"oon", "ôn"},
    {"oonf", "ồn"},
    {"oonff", "ônf"},
    {"oong", "ông"},
    {"oongf", "ồng"},
    {"oongff", "ôngf"},
    {"oongj", "ộng"},
    {"oongjj", "ôngj"},
    {"oongr", "ổng"},
    {"oongrr", "ôngr"},
    {"oongs", "ống"},
    {"oongss", "ôngs"},
    {"oongx", "ỗng"},
    {"oongxx", "ôngx"},
    {"oonj", "ộn"},
    {"oonjj", "ônj"},
    {"oonr", "ổn"},
    {"oonrr", "ônr"},
    {"oons", "ốn"},
    {"oonss", "ôns"},
    {"oonx", "ỗn"},
    {"oonxx", "ônx"},
    {"ooo", "oo"},
    {"oooc", "ooc"},
    // {"ooocf", "oòc"},
    // {"ooocff", "oocf"},
    {"ooocj", "oọc"},
    {"ooocjj", "oocj"},
    // {"ooocr", "oỏc"},
    // {"ooocrr", "oocr"},
    {"ooocs", "oóc"},
    {"ooocss", "oocs"},
    // {"ooocx", "oõc"},
    // {"ooocxx", "oocx"},
    {"ooon", "oon"},
    {"ooong", "oong"},
    {"ooongf", "oòng"},
    {"ooongff", "oongf"},
    {"ooongj", "oọng"},
    {"ooongjj", "oongj"},
    {"ooongr", "oỏng"},
    {"ooongrr", "oongr"},
    {"ooongs", "oóng"},
    {"ooongss", "oongs"},
    {"ooongx", "oõng"},
    {"ooongxx", "oongx"},
    {"oop", "ôp"},
    // {"oopf", "ồp"},
    // {"oopff", "ôpf"},
    {"oopj", "ộp"},
    {"oopjj", "ôpj"},
    // {"oopr", "ổp"},
    // {"ooprr", "ôpr"},
    {"oops", "ốp"},
    {"oopss", "ôps"},
    // {"oopx", "ỗp"},
    // {"oopxx", "ôpx"},
    {"oor", "ổ"},
    {"oorr", "ôr"},
    {"oos", "ố"},
    {"ooss", "ôs"},
    {"oot", "ôt"},
    // {"ootf", "ồt"},
    // {"ootff", "ôtf"},
    {"ootj", "ột"},
    {"ootjj", "ôtj"},
    // {"ootr", "ổt"},
    // {"ootrr", "ôtr"},
    {"oots", "ốt"},
    {"ootss", "ôts"},
    // {"ootx", "ỗt"},
    // {"ootxx", "ôtx"},
    {"oox", "ỗ"},
    {"ooxx", "ôx"},
    {"op", "op"},
    // {"opf", "òp"},
    // {"opff", "opf"},
    {"opj", "ọp"},
    {"opjj", "opj"},
    // {"opr", "ỏp"},
    // {"oprr", "opr"},
    {"ops", "óp"},
    {"opss", "ops"},
    // {"opx", "õp"},
    // {"opxx", "opx"},
    {"or", "ỏ"},
    {"orr", "or"},
    {"os", "ó"},
    {"oss", "os"},
    {"ot", "ot"},
    // {"otf", "òt"},
    // {"otff", "otf"},
    {"otj", "ọt"},
    {"otjj", "otj"},
    // {"otr", "ỏt"},
    // {"otrr", "otr"},
    {"ots", "ót"},
    {"otss", "ots"},
    // {"otx", "õt"},
    // {"otxx", "otx"},
    {"ow", "ơ"},
    {"owf", "ờ"},
    {"owff", "ơf"},
    {"owi", "ơi"},
    {"owif", "ời"},
    {"owiff", "ơif"},
    {"owij", "ợi"},
    {"owijj", "ơij"},
    {"owir", "ởi"},
    {"owirr", "ơir"},
    {"owis", "ới"},
    {"owiss", "ơis"},
    {"owix", "ỡi"},
    {"owixx", "ơix"},
    {"owj", "ợ"},
    {"owjj", "ơj"},
    {"owm", "ơm"},
    {"owmf", "ờm"},
    {"owmff", "ơmf"},
    {"owmj", "ợm"},
    {"owmjj", "ơmj"},
    {"owmr", "ởm"},
    {"owmrr", "ơmr"},
    {"owms", "ớm"},
    {"owmss", "ơms"},
    {"owmx", "ỡm"},
    {"owmxx", "ơmx"},
    {"own", "ơn"},
    {"ownf", "ờn"},
    {"ownff", "ơnf"},
    {"ownj", "ợn"},
    {"ownjj", "ơnj"},
    {"ownr", "ởn"},
    {"ownrr", "ơnr"},
    {"owns", "ớn"},
    {"ownss", "ơns"},
    {"ownx", "ỡn"},
    {"ownxx", "ơnx"},
    {"owp", "ơp"},
    // {"owpf", "ờp"},
    // {"owpff", "ơpf"},
    {"owpj", "ợp"},
    {"owpjj", "ơpj"},
    // {"owpr", "ởp"},
    // {"owprr", "ơpr"},
    {"owps", "ớp"},
    {"owpss", "ơps"},
    // {"owpx", "ỡp"},
    // {"owpxx", "ơpx"},
    {"owr", "ở"},
    {"owrr", "ơr"},
    {"ows", "ớ"},
    {"owss", "ơs"},
    {"owt", "ơt"},
    // {"owtf", "ờt"},
    // {"owtff", "ơtf"},
    {"owtj", "ợt"},
    {"owtjj", "ơtj"},
    // {"owtr", "ởt"},
    // {"owtrr", "ơtr"},
    {"owts", "ớt"},
    {"owtss", "ơts"},
    // {"owtx", "ỡt"},
    // {"owtxx", "ơtx"},
    {"oww", "ow"},
    {"owx", "ỡ"},
    {"owxx", "ơx"},
    {"ox", "õ"},
    {"oxx", "ox"},
    {"q", "q"},
    {"qu", "qu"},
    // {"quf", "qù"},
    // {"quff", "quf"},
    // {"quj", "qụ"},
    // {"qujj", "quj"},
    {"quo", "quo"},
    {"quof", "quò"},
    {"quoff", "quof"},
    {"quoj", "quọ"},
    {"quojj", "quoj"},
    {"quor", "quỏ"},
    {"quorr", "quor"},
    {"quos", "quó"},
    {"quoss", "quos"},
    {"quow", "quơ"},
    {"quowc", "quơc"},
    // {"quowcf", "quờc"},
    // {"quowcff", "quơcf"},
    // {"quowcj", "quợc"},
    // {"quowcjj", "quơcj"},
    // {"quowcr", "quởc"},
    // {"quowcrr", "quơcr"},
    // {"quowcs", "quớc"},
    // {"quowcss", "quơcs"},
    // {"quowcx", "quỡc"},
    // {"quowcxx", "quơcx"},
    {"quowf", "quờ"},
    {"quowff", "quơf"},
    {"quowi", "quơi"},
    {"quowif", "quời"},
    {"quowiff", "quơif"},
    {"quowij", "quợi"},
    {"quowijj", "quơij"},
    {"quowir", "quởi"},
    {"quowirr", "quơir"},
    {"quowis", "quới"},
    {"quowiss", "quơis"},
    {"quowix", "quỡi"},
    {"quowixx", "quơix"},
    {"quowj", "quợ"},
    {"quowjj", "quơj"},
    {"quowm", "quơm"},
    {"quowmf", "quờm"},
    {"quowmff", "quơmf"},
    {"quowmj", "quợm"},
    {"quowmjj", "quơmj"},
    {"quowmr", "quởm"},
    {"quowmrr", "quơmr"},
    {"quowms", "quớm"},
    {"quowmss", "quơms"},
    {"quowmx", "quỡm"},
    {"quowmxx", "quơmx"},
    {"quown", "quơn"},
    {"quownf", "quờn"},
    {"quownff", "quơnf"},
    {"quowng", "quơng"},
    // {"quowngf", "quờng"},
    // {"quowngff", "quơngf"},
    // {"quowngj", "quợng"},
    // {"quowngjj", "quơngj"},
    // {"quowngr", "quởng"},
    // {"quowngrr", "quơngr"},
    // {"quowngs", "quớng"},
    // {"quowngss", "quơngs"},
    // {"quowngx", "quỡng"},
    // {"quowngxx", "quơngx"},
    {"quownj", "quợn"},
    {"quownjj", "quơnj"},
    {"quownr", "quởn"},
    {"quownrr", "quơnr"},
    {"quowns", "quớn"},
    {"quownss", "quơns"},
    {"quownx", "quỡn"},
    {"quownxx", "quơnx"},
    {"quowp", "quơp"},
    // {"quowpf", "quờp"},
    // {"quowpff", "quơpf"},
    // {"quowpj", "quợp"},
    // {"quowpjj", "quơpj"},
    // {"quowpr", "quởp"},
    // {"quowprr", "quơpr"},
    {"quowps", "quớp"},
    {"quowpss", "quơps"},
    // {"quowpx", "quỡp"},
    // {"quowpxx", "quơpx"},
    {"quowr", "quở"},
    {"quowrr", "quơr"},
    {"quows", "quớ"},
    {"quowss", "quơs"},
    {"quowt", "quơt"},
    // {"quowtf", "quờt"},
    // {"quowtff", "quơtf"},
    {"quowtj", "quợt"},
    {"quowtjj", "quơtj"},
    // {"quowtr", "quởt"},
    // {"quowtrr", "quơtr"},
    {"quowts", "quớt"},
    {"quowtss", "quơts"},
    // {"quowtx", "quỡt"},
    // {"quowtxx", "quơtx"},
    {"quowu", "quơu"},
    // {"quowuf", "quờu"},
    // {"quowuff", "quơuf"},
    // {"quowuj", "quợu"},
    // {"quowujj", "quơuj"},
    // {"quowur", "quởu"},
    // {"quowurr", "quơur"},
    // {"quowus", "quớu"},
    // {"quowuss", "quơus"},
    // {"quowux", "quỡu"},
    // {"quowuxx", "quơux"},
    {"quoww", "quow"},
    {"quowx", "quỡ"},
    {"quowxx", "quơx"},
    {"quox", "quõ"},
    {"quoxx", "quox"},
    // {"qur", "qủ"},
    // {"qurr", "qur"},
    // {"qus", "qú"},
    // {"quss", "qus"},
    // {"qux", "qũ"},
    // {"quxx", "qux"},
    {"qw", "qw"},
    {"quw", "quw"},
    {"t", "t"},
    {"th", "th"},
    {"thu", "thu"},
    {"thuf", "thù"},
    {"thuff", "thuf"},
    {"thuj", "thụ"},
    {"thujj", "thuj"},
    {"thuo", "thuo"},
    // {"thuof", "thuò"},
    {"thuoff", "thuof"},
    // {"thuoj", "thuọ"},
    {"thuojj", "thuoj"},
    // {"thuor", "thuỏ"},
    {"thuorr", "thuor"},
    // {"thuos", "thuó"},
    {"thuoss", "thuos"},
    {"thuow", "thuơ"},
    {"thuowc", "thươc"},
    // {"thuowcf", "thườc"},
    // {"thuowcff", "thươcf"},
    {"thuowcj", "thược"},
    {"thuowcjj", "thươcj"},
    // {"thuowcr", "thưởc"},
    // {"thuowcrr", "thươcr"},
    {"thuowcs", "thước"},
    {"thuowcss", "thươcs"},
    // {"thuowcx", "thưỡc"},
    // {"thuowcxx", "thươcx"},
    {"thuowf", "thuờ"},
    {"thuowff", "thuơf"},
    {"thuowj", "thuợ"},
    {"thuowjj", "thuơj"},
    {"thuowm", "thươm"},
    {"thuowmf", "thườm"},
    {"thuowmff", "thươmf"},
    {"thuowmj", "thượm"},
    {"thuowmjj", "thươmj"},
    {"thuowmr", "thưởm"},
    {"thuowmrr", "thươmr"},
    {"thuowms", "thướm"},
    {"thuowmss", "thươms"},
    {"thuowmx", "thưỡm"},
    {"thuowmxx", "thươmx"},
    {"thuown", "thươn"},
    {"thuownf", "thườn"},
    {"thuownff", "thươnf"},
    {"thuowng", "thương"},
    {"thuowngf", "thường"},
    {"thuowngff", "thươngf"},
    {"thuowngj", "thượng"},
    {"thuowngjj", "thươngj"},
    {"thuowngr", "thưởng"},
    {"thuowngrr", "thươngr"},
    {"thuowngs", "thướng"},
    {"thuowngss", "thươngs"},
    {"thuowngx", "thưỡng"},
    {"thuowngxx", "thươngx"},
    {"thuownj", "thượn"},
    {"thuownjj", "thươnj"},
    {"thuownr", "thưởn"},
    {"thuownrr", "thươnr"},
    {"thuowns", "thướn"},
    {"thuownss", "thươns"},
    {"thuownx", "thưỡn"},
    {"thuownxx", "thươnx"},
    {"thuowp", "thươp"},
    // {"thuowpf", "thườp"},
    // {"thuowpff", "thươpf"},
    {"thuowpj", "thượp"},
    {"thuowpjj", "thươpj"},
    // {"thuowpr", "thưởp"},
    // {"thuowprr", "thươpr"},
    {"thuowps", "thướp"},
    {"thuowpss", "thươps"},
    // {"thuowpx", "thưỡp"},
    // {"thuowpxx", "thươpx"},
    {"thuowr", "thuở"},
    {"thuowrr", "thuơr"},
    {"thuows", "thuớ"},
    {"thuowss", "thuơs"},
    {"thuowt", "thươt"},
    // {"thuowtf", "thườt"},
    // {"thuowtff", "thươtf"},
    {"thuowtj", "thượt"},
    {"thuowtjj", "thươtj"},
    // {"thuowtr", "thưởt"},
    // {"thuowtrr", "thươtr"},
    {"thuowts", "thướt"},
    {"thuowtss", "thươts"},
    // {"thuowtx", "thưỡt"},
    // {"thuowtxx", "thươtx"},
    {"thuoww", "thươ"},
    {"thuowwc", "thươc"},
    // {"thuowwcf", "thườc"},
    // {"thuowwcff", "thươcf"},
    {"thuowwcj", "thược"},
    {"thuowwcjj", "thươcj"},
    // {"thuowwcr", "thưởc"},
    // {"thuowwcrr", "thươcr"},
    {"thuowwcs", "thước"},
    {"thuowwcss", "thươcs"},
    // {"thuowwcx", "thưỡc"},
    // {"thuowwcxx", "thươcx"},
    {"thuowwf", "thườ"},
    {"thuowwff", "thươf"},
    {"thuowwi", "thươi"},
    {"thuowwif", "thười"},
    {"thuowwiff", "thươif"},
    {"thuowwij", "thượi"},
    {"thuowwijj", "thươij"},
    {"thuowwir", "thưởi"},
    {"thuowwirr", "thươir"},
    {"thuowwis", "thưới"},
    {"thuowwiss", "thươis"},
    {"thuowwix", "thưỡi"},
    {"thuowwixx", "thươix"},
    {"thuowwj", "thượ"},
    {"thuowwjj", "thươj"},
    {"thuowwm", "thươm"},
    {"thuowwmf", "thườm"},
    {"thuowwmff", "thươmf"},
    {"thuowwmj", "thượm"},
    {"thuowwmjj", "thươmj"},
    {"thuowwmr", "thưởm"},
    {"thuowwmrr", "thươmr"},
    {"thuowwms", "thướm"},
    {"thuowwmss", "thươms"},
    {"thuowwmx", "thưỡm"},
    {"thuowwmxx", "thươmx"},
    {"thuowwn", "thươn"},
    {"thuowwnf", "thườn"},
    {"thuowwnff", "thươnf"},
    {"thuowwng", "thương"},
    {"thuowwngf", "thường"},
    {"thuowwngff", "thươngf"},
    {"thuowwngj", "thượng"},
    {"thuowwngjj", "thươngj"},
    {"thuowwngr", "thưởng"},
    {"thuowwngrr", "thươngr"},
    {"thuowwngs", "thướng"},
    {"thuowwngss", "thươngs"},
    {"thuowwngx", "thưỡng"},
    {"thuowwngxx", "thươngx"},
    {"thuowwnj", "thượn"},
    {"thuowwnjj", "thươnj"},
    {"thuowwnr", "thưởn"},
    {"thuowwnrr", "thươnr"},
    {"thuowwns", "thướn"},
    {"thuowwnss", "thươns"},
    {"thuowwnx", "thưỡn"},
    {"thuowwnxx", "thươnx"},
    {"thuowwp", "thươp"},
    // {"thuowwpf", "thườp"},
    // {"thuowwpff", "thươpf"},
    {"thuowwpj", "thượp"},
    {"thuowwpjj", "thươpj"},
    // {"thuowwpr", "thưởp"},
    // {"thuowwprr", "thươpr"},
    {"thuowwps", "thướp"},
    {"thuowwpss", "thươps"},
    // {"thuowwpx", "thưỡp"},
    // {"thuowwpxx", "thươpx"},
    {"thuowwr", "thưở"},
    {"thuowwrr", "thươr"},
    {"thuowws", "thướ"},
    {"thuowwss", "thươs"},
    {"thuowwt", "thươt"},
    // {"thuowwtf", "thườt"},
    // {"thuowwtff", "thươtf"},
    {"thuowwtj", "thượt"},
    {"thuowwtjj", "thươtj"},
    // {"thuowwtr", "thưởt"},
    // {"thuowwtrr", "thươtr"},
    {"thuowwts", "thướt"},
    {"thuowwtss", "thươts"},
    // {"thuowwtx", "thưỡt"},
    // {"thuowwtxx", "thươtx"},
    {"thuowwu", "thươu"},
    {"thuowwuf", "thườu"},
    {"thuowwuff", "thươuf"},
    {"thuowwuj", "thượu"},
    {"thuowwujj", "thươuj"},
    {"thuowwur", "thưởu"},
    {"thuowwurr", "thươur"},
    {"thuowwus", "thướu"},
    {"thuowwuss", "thươus"},
    {"thuowwux", "thưỡu"},
    {"thuowwuxx", "thươux"},
    {"thuowww", "thuow"},
    {"thuowwx", "thưỡ"},
    {"thuowwxx", "thươx"},
    {"thuowx", "thuỡ"},
    {"thuowxx", "thuơx"},
    // {"thuox", "thuõ"},
    // {"thuoxx", "thuox"},
    {"thur", "thủ"},
    {"thurr", "thur"},
    {"thus", "thú"},
    {"thuss", "thus"},
    {"thux", "thũ"},
    {"thuxx", "thux"},
    {"u", "u"},
    {"ua", "ua"},
    {"uaf", "ùa"},
    {"uaff", "uaf"},
    {"uaj", "ụa"},
    {"uajj", "uaj"},
    {"uar", "ủa"},
    {"uarr", "uar"},
    {"uas", "úa"},
    {"uass", "uas"},
    {"uax", "ũa"},
    {"uaxx", "uax"},
    {"uc", "uc"},
    // {"ucf", "ùc"},
    // {"ucff", "ucf"},
    {"ucj", "ục"},
    {"ucjj", "ucj"},
    // {"ucr", "ủc"},
    // {"ucrr", "ucr"},
    {"ucs", "úc"},
    {"ucss", "ucs"},
    // {"ucx", "ũc"},
    // {"ucxx", "ucx"},
    {"uf", "ù"},
    {"uff", "uf"},
    {"ui", "ui"},
    {"uif", "ùi"},
    {"uiff", "uif"},
    {"uij", "ụi"},
    {"uijj", "uij"},
    {"uir", "ủi"},
    {"uirr", "uir"},
    {"uis", "úi"},
    {"uiss", "uis"},
    {"uix", "ũi"},
    {"uixx", "uix"},
    {"uj", "ụ"},
    {"ujj", "uj"},
    {"um", "um"},
    {"umf", "ùm"},
    {"umff", "umf"},
    {"umj", "ụm"},
    {"umjj", "umj"},
    {"umr", "ủm"},
    {"umrr", "umr"},
    {"ums", "úm"},
    {"umss", "ums"},
    {"umx", "ũm"},
    {"umxx", "umx"},
    {"un", "un"},
    {"unf", "ùn"},
    {"unff", "unf"},
    {"ung", "ung"},
    {"ungf", "ùng"},
    {"ungff", "ungf"},
    {"ungj", "ụng"},
    {"ungjj", "ungj"},
    {"ungr", "ủng"},
    {"ungrr", "ungr"},
    {"ungs", "úng"},
    {"ungss", "ungs"},
    {"ungx", "ũng"},
    {"ungxx", "ungx"},
    {"unj", "ụn"},
    {"unjj", "unj"},
    {"unr", "ủn"},
    {"unrr", "unr"},
    {"uns", "ún"},
    {"unss", "uns"},
    {"unx", "ũn"},
    {"unxx", "unx"},
    {"uo", "uo"},
    // {"uof", "uò"},
    // {"uoff", "uof"},
    // {"uoj", "uọ"},
    // {"uojj", "uoj"},
    // {"uor", "uỏ"},
    // {"uorr", "uor"},
    // {"uos", "uó"},
    // {"uoss", "uos"},
    {"uow", "uơ"},
    {"uowc", "ươc"},
    // {"uowcf", "ườc"},
    // {"uowcff", "ươcf"},
    {"uowcj", "ược"},
    {"uowcjj", "ươcj"},
    // {"uowcr", "ưởc"},
    // {"uowcrr", "ươcr"},
    {"uowcs", "ước"},
    {"uowcss", "ươcs"},
    // {"uowcx", "ưỡc"},
    // {"uowcxx", "ươcx"},
    {"uowf", "uờ"},
    {"uowff", "uơf"},
    {"uowi", "ươi"},
    {"uwoi", "ươi"},
    {"uowif", "ười"},
    {"uowiff", "ươif"},
    {"uowij", "ượi"},
    {"uowijj", "ươij"},
    {"uowir", "ưởi"},
    {"uowirr", "ươir"},
    {"uowis", "ưới"},
    {"uowiss", "ươis"},
    {"uowix", "ưỡi"},
    {"uowixx", "ươix"},
    {"uowj", "uợ"},
    {"uowjj", "uơj"},
    {"uowm", "ươm"},
    {"uowmf", "ườm"},
    {"uowmff", "ươmf"},
    {"uowmj", "ượm"},
    {"uowmjj", "ươmj"},
    {"uowmr", "ưởm"},
    {"uowmrr", "ươmr"},
    {"uowms", "ướm"},
    {"uowmss", "ươms"},
    {"uowmx", "ưỡm"},
    {"uowmxx", "ươmx"},
    {"uown", "ươn"},
    {"uownf", "ườn"},
    {"uownff", "ươnf"},
    {"uowng", "ương"},
    {"uowngf", "ường"},
    {"uowngff", "ươngf"},
    {"uowngj", "ượng"},
    {"uowngjj", "ươngj"},
    {"uowngr", "ưởng"},
    {"uowngrr", "ươngr"},
    {"uowngs", "ướng"},
    {"uowngss", "ươngs"},
    {"uowngx", "ưỡng"},
    {"uowngxx", "ươngx"},
    {"uownj", "ượn"},
    {"uownjj", "ươnj"},
    {"uownr", "ưởn"},
    {"uownrr", "ươnr"},
    {"uowns", "ướn"},
    {"uownss", "ươns"},
    {"uownx", "ưỡn"},
    {"uownxx", "ươnx"},
    {"uowp", "ươp"},
    // {"uowpf", "ườp"},
    // {"uowpff", "ươpf"},
    {"uowpj", "ượp"},
    {"uowpjj", "ươpj"},
    // {"uowpr", "ưởp"},
    // {"uowprr", "ươpr"},
    {"uowps", "ướp"},
    {"uowpss", "ươps"},
    // {"uowpx", "ưỡp"},
    // {"uowpxx", "ươpx"},
    {"uowr", "uở"},
    {"uowrr", "uơr"},
    {"uows", "uớ"},
    {"uowss", "uơs"},
    {"uowt", "ươt"},
    // {"uowtf", "ườt"},
    // {"uowtff", "ươtf"},
    {"uowtj", "ượt"},
    {"uowtjj", "ươtj"},
    // {"uowtr", "ưởt"},
    // {"uowtrr", "ươtr"},
    {"uowts", "ướt"},
    {"uowtss", "ươts"},
    // {"uowtx", "ưỡt"},
    // {"uowtxx", "ươtx"},
    {"uowu", "ươu"},
    {"uwou", "ươu"},
    {"uowuf", "ườu"},
    {"uowuff", "ươuf"},
    {"uowuj", "ượu"},
    {"uowujj", "ươuj"},
    {"uowur", "ưởu"},
    {"uowurr", "ươur"},
    {"uowus", "ướu"},
    {"uowuss", "ươus"},
    {"uowux", "ưỡu"},
    {"uowuxx", "ươux"},
    {"uoww", "ươ"},
    {"uowww", "uow"},
    {"uowx", "uỡ"},
    {"uowxx", "uơx"},
    {"uox", "ũo"},
    {"uoxx", "uox"},
    {"up", "up"},
    // {"upf", "ùp"},
    // {"upff", "upf"},
    {"upj", "ụp"},
    {"upjj", "upj"},
    // {"upr", "ủp"},
    // {"uprr", "upr"},
    {"ups", "úp"},
    {"upss", "ups"},
    // {"upx", "ũp"},
    // {"upxx", "upx"},
    {"ur", "ủ"},
    {"urr", "ur"},
    {"us", "ú"},
    {"uss", "us"},
    {"ut", "ut"},
    // {"utf", "ùt"},
    // {"utff", "utf"},
    {"utj", "ụt"},
    {"utjj", "utj"},
    // {"utr", "ủt"},
    // {"utrr", "utr"},
    {"uts", "út"},
    {"utss", "uts"},
    // {"utx", "ũt"},
    // {"utxx", "utx"},
    {"uw", "ư"},
    {"uwa", "ưa"},
    {"uwaf", "ừa"},
    {"uwaff", "ưaf"},
    {"uwaj", "ựa"},
    {"uwajj", "ưaj"},
    {"uwar", "ửa"},
    {"uwarr", "ưar"},
    {"uwas", "ứa"},
    {"uwass", "ưas"},
    {"uwax", "ữa"},
    {"uwaxx", "ưax"},
    {"uwc", "ưc"},
    // {"uwcf", "ừc"},
    // {"uwcff", "ưcf"},
    {"uwcj", "ực"},
    {"uwcjj", "ưcj"},
    // {"uwcr", "ửc"},
    // {"uwcrr", "ưcr"},
    {"uwcs", "ức"},
    {"uwcss", "ưcs"},
    // {"uwcx", "ữc"},
    // {"uwcxx", "ưcx"},
    {"uwf", "ừ"},
    {"uwff", "ưf"},
    {"uwi", "ưi"},
    {"uwif", "ừi"},
    {"uwiff", "ưif"},
    {"uwij", "ựi"},
    {"uwijj", "ưij"},
    {"uwir", "ửi"},
    {"uwirr", "ưir"},
    {"uwis", "ứi"},
    {"uwiss", "ưis"},
    {"uwix", "ữi"},
    {"uwixx", "ưix"},
    {"uwj", "ự"},
    {"uwjj", "ưj"},
    {"uwm", "ưm"},
    {"uwmf", "ừm"},
    {"uwmff", "ưmf"},
    {"uwmj", "ựm"},
    {"uwmjj", "ưmj"},
    {"uwmr", "ửm"},
    {"uwmrr", "ưmr"},
    {"uwms", "ứm"},
    {"uwmss", "ưms"},
    {"uwmx", "ữm"},
    {"uwmxx", "ưmx"},
    {"uwn", "ưn"},
    {"uwnf", "ừn"},
    {"uwnff", "ưnf"},
    {"uwng", "ưng"},
    {"uwngf", "ừng"},
    {"uwngff", "ưngf"},
    {"uwngj", "ựng"},
    {"uwngjj", "ưngj"},
    {"uwngr", "ửng"},
    {"uwngrr", "ưngr"},
    {"uwngs", "ứng"},
    {"uwngss", "ưngs"},
    {"uwngx", "ững"},
    {"uwngxx", "ưngx"},
    {"uwnj", "ựn"},
    {"uwnjj", "ưnj"},
    {"uwnr", "ửn"},
    {"uwnrr", "ưnr"},
    {"uwns", "ứn"},
    {"uwnss", "ưns"},
    {"uwnx", "ữn"},
    {"uwnxx", "ưnx"},
    {"uwr", "ử"},
    {"uwrr", "ưr"},
    {"uws", "ứ"},
    {"uwss", "ưs"},
    {"uwt", "ưt"},
    // {"uwtf", "ừt"},
    // {"uwtff", "ưtf"},
    {"uwtj", "ựt"},
    {"uwtjj", "ưtj"},
    // {"uwtr", "ửt"},
    // {"uwtrr", "ưtr"},
    {"uwts", "ứt"},
    {"uwtss", "ưts"},
    // {"uwtx", "ữt"},
    // {"uwtxx", "ưtx"},
    {"uwu", "ưu"},
    {"uwuf", "ừu"},
    {"uwuff", "ưuf"},
    {"uwuj", "ựu"},
    {"uwujj", "ưuj"},
    {"uwur", "ửu"},
    {"uwurr", "ưur"},
    {"uwus", "ứu"},
    {"uwuss", "ưus"},
    {"uwux", "ữu"},
    {"uwuxx", "ưux"},
    {"uww", "uw"},
    {"uwx", "ữ"},
    {"uwxx", "ưx"},
    {"ux", "ũ"},
    {"uxx", "ux"},
    {"w", "ư"},
    {"wa", "ưa"},
    {"waf", "ừa"},
    {"waff", "ưaf"},
    {"waj", "ựa"},
    {"wajj", "ưaj"},
    {"war", "ửa"},
    {"warr", "ưar"},
    {"was", "ứa"},
    {"wass", "ưas"},
    {"wax", "ữa"},
    {"waxx", "ưax"},
    {"wc", "ưc"},
    // {"wcf", "ừc"},
    // {"wcff", "ưcf"},
    {"wcj", "ực"},
    {"wcjj", "ưcj"},
    // {"wcr", "ửc"},
    // {"wcrr", "ưcr"},
    {"wcs", "ức"},
    {"wcss", "ưcs"},
    // {"wcx", "ữc"},
    // {"wcxx", "ưcx"},
    {"wf", "ừ"},
    {"wff", "ưf"},
    {"wi", "ưi"},
    {"wif", "ừi"},
    {"wiff", "ưif"},
    {"wij", "ựi"},
    {"wijj", "ưij"},
    {"wir", "ửi"},
    {"wirr", "ưir"},
    {"wis", "ứi"},
    {"wiss", "ưis"},
    {"wix", "ữi"},
    {"wixx", "ưix"},
    {"wj", "ự"},
    {"wjj", "ưj"},
    {"wm", "ưm"},
    {"wmf", "ừm"},
    {"wmff", "ưmf"},
    {"wmj", "ựm"},
    {"wmjj", "ưmj"},
    {"wmr", "ửm"},
    {"wmrr", "ưmr"},
    {"wms", "ứm"},
    {"wmss", "ưms"},
    {"wmx", "ữm"},
    {"wmxx", "ưmx"},
    {"wn", "ưn"},
    {"wnf", "ừn"},
    {"wnff", "ưnf"},
    {"wng", "ưng"},
    {"wngf", "ừng"},
    {"wngff", "ưngf"},
    {"wngj", "ựng"},
    {"wngjj", "ưngj"},
    {"wngr", "ửng"},
    {"wngrr", "ưngr"},
    {"wngs", "ứng"},
    {"wngss", "ưngs"},
    {"wngx", "ững"},
    {"wngxx", "ưngx"},
    {"wnj", "ựn"},
    {"wnjj", "ưnj"},
    {"wnr", "ửn"},
    {"wnrr", "ưnr"},
    {"wns", "ứn"},
    {"wnss", "ưns"},
    {"wnx", "ữn"},
    {"wnxx", "ưnx"},
    {"wr", "ử"},
    {"wrr", "ưr"},
    {"ws", "ứ"},
    {"wss", "ưs"},
    {"wt", "ưt"},
    // {"wtf", "ừt"},
    // {"wtff", "ưtf"},
    {"wtj", "ựt"},
    {"wtjj", "ưtj"},
    // {"wtr", "ửt"},
    // {"wtrr", "ưtr"},
    {"wts", "ứt"},
    {"wtss", "ưts"},
    // {"wtx", "ữt"},
    // {"wtxx", "ưtx"},
    {"wu", "ưu"},
    {"wuf", "ừu"},
    {"wuff", "ưuf"},
    {"wuj", "ựu"},
    {"wujj", "ưuj"},
    {"wur", "ửu"},
    {"wurr", "ưur"},
    {"wus", "ứu"},
    {"wuss", "ưus"},
    {"wux", "ữu"},
    {"wuxx", "ưux"},
    {"ww", "w"},
    {"www", "ww"},
    {"wwww", "www"},
    {"wx", "ữ"},
    {"wxx", "ưx"},
    {"y", "y"},
    {"ya", "ya"},
    // {"yaf", "ỳa"},
    // {"yaff", "yaf"},
    // {"yaj", "ỵa"},
    // {"yajj", "yaj"},
    // {"yar", "ỷa"},
    // {"yarr", "yar"},
    // {"yas", "ýa"},
    // {"yass", "yas"},
    // {"yax", "ỹa"},
    // {"yaxx", "yax"},
    {"yc", "yc"},
    {"ych", "ych"},
    // {"ychf", "ỳch"},
    // {"ychff", "ychf"},
    // {"ychj", "ỵch"},
    // {"ychjj", "ychj"},
    // {"ychr", "ỷch"},
    // {"ychrr", "ychr"},
    // {"ychs", "ých"},
    // {"ychss", "ychs"},
    // {"ychx", "ỹch"},
    // {"ychxx", "ychx"},
    {"yf", "ỳ"},
    {"yff", "yf"},
    {"yj", "ỵ"},
    {"yjj", "yj"},
    {"yn", "yn"},
    // {"ynf", "ỳn"},
    // {"ynff", "ynf"},
    // {"ynj", "ỵn"},
    // {"ynjj", "ynj"},
    {"ynn", "ynn"},
    // {"ynnf", "ỳnn"},
    // {"ynnff", "ynnf"},
    // {"ynnj", "ỵnn"},
    // {"ynnjj", "ynnj"},
    // {"ynnr", "ỷnn"},
    // {"ynnrr", "ynnr"},
    // {"ynns", "ýnn"},
    // {"ynnss", "ynns"},
    // {"ynnx", "ỹnn"},
    // {"ynnxx", "ynnx"},
    // {"ynr", "ỷn"},
    // {"ynrr", "ynr"},
    // {"yns", "ýn"},
    // {"ynss", "yns"},
    // {"ynx", "ỹn"},
    // {"ynxx", "ynx"},
    {"yp", "yp"},
    // {"ypf", "ỳp"},
    // {"ypff", "ypf"},
    // {"ypj", "ỵp"},
    // {"ypjj", "ypj"},
    // {"ypr", "ỷp"},
    // {"yprr", "ypr"},
    // {"yps", "ýp"},
    // {"ypss", "yps"},
    // {"ypx", "ỹp"},
    // {"ypxx", "ypx"},
    {"yr", "ỷ"},
    {"yrr", "yr"},
    {"ys", "ý"},
    {"yss", "ys"},
    {"yt", "yt"},
    // {"ytf", "ỳt"},
    // {"ytff", "ytf"},
    {"ytj", "ỵt"},
    {"ytjj", "ytj"},
    // {"ytr", "ỷt"},
    // {"ytrr", "ytr"},
    {"yts", "ýt"},
    {"ytss", "yts"},
    // {"ytx", "ỹt"},
    // {"ytxx", "ytx"},
    {"yu", "yu"},
    // {"yuf", "ỳu"},
    // {"yuff", "yuf"},
    // {"yuj", "ỵu"},
    // {"yujj", "yuj"},
    // {"yur", "ỷu"},
    // {"yurr", "yur"},
    // {"yus", "ýu"},
    // {"yuss", "yus"},
    // {"yux", "ỹu"},
    // {"yuxx", "yux"},
    {"yx", "ỹ"},
    {"yxx", "yx"},
};

void setup(Instance *instance) {
    instance->eventDispatcher().schedule([instance]() {
        auto *unikey = instance->addonManager().addon("unikey", true);
        FCITX_ASSERT(unikey);
        auto defaultGroup = instance->inputMethodManager().currentGroup();
        defaultGroup.inputMethodList().clear();
        defaultGroup.inputMethodList().push_back(
            InputMethodGroupItem("keyboard-us"));
        defaultGroup.inputMethodList().push_back(
            InputMethodGroupItem("unikey"));
        defaultGroup.setDefaultInputMethod("");
        instance->inputMethodManager().setGroup(defaultGroup);
    });
}

void testBasic(Instance *instance) {
    instance->eventDispatcher().schedule([instance]() {
        auto *unikey = instance->addonManager().addon("unikey", true);
        FCITX_ASSERT(unikey);
        auto *testfrontend = instance->addonManager().addon("testfrontend");
        auto uuid =
            testfrontend->call<ITestFrontend::createInputContext>("testapp");
        auto *ic = instance->inputContextManager().findByUUID(uuid);
        ic->setCapabilityFlags(CapabilityFlag::SurroundingText);
        testfrontend->call<ITestFrontend::pushCommitExpectation>("ăo ");
        testfrontend->call<ITestFrontend::pushCommitExpectation>("âo ");
        testfrontend->call<ITestFrontend::pushCommitExpectation>("ăo ");
        testfrontend->call<ITestFrontend::pushCommitExpectation>("ăo");
        testfrontend->call<ITestFrontend::pushCommitExpectation>("awoo ");
        testfrontend->call<ITestFrontend::pushCommitExpectation>("awo");
        testfrontend->call<ITestFrontend::pushCommitExpectation>("aao");
        testfrontend->call<ITestFrontend::pushCommitExpectation>("aao");
        testfrontend->call<ITestFrontend::pushCommitExpectation>("aao");
        testfrontend->call<ITestFrontend::pushCommitExpectation>("aao");
        testfrontend->call<ITestFrontend::pushCommitExpectation>("aao");
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Control+space"),
                                                    false);
        RawConfig config;
        config.setValueByPath("InputMode", "Pre-edit");
        config.setValueByPath("SpellCheck", "False");
        unikey->setConfig(config);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("w"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("o"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("space"), false);

        config.setValueByPath("Macro", "False");
        unikey->setConfig(config);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("b"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("o"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("space"), false);

        config.setValueByPath("AutoNonVnRestore", "True");
        unikey->setConfig(config);

        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("w"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("o"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("space"), false);

        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("w"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("o"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        config.setValueByPath("SpellCheck", "True");
        unikey->setConfig(config);

        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("w"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("o"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("o"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("space"), false);

        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("w"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("o"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("o"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("o"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("o"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("o"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("o"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key(FcitxKey_ssharp),
                                                    false);

        config.setValueByPath("AutoNonVnRestore", "False");
        config.setValueByPath("SpellCheck", "False");
        config.setValueByPath("Macro", "True");
        unikey->setConfig(config);
        for (const auto &[_, expect] : expectedTelexData) {
            testfrontend->call<ITestFrontend::pushCommitExpectation>(expect);
        }

        for (const auto &[key, _] : expectedTelexData) {
            for (char c : key) {
                const char keyStr[2] = {c, '\0'};
                testfrontend->call<ITestFrontend::keyEvent>(uuid, Key(keyStr),
                                                            false);
            }
            testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"),
                                                        false);
        }

        ic->reset();
        ic->surroundingText().setText("q", 1, 1);
        ic->updateSurroundingText();
        testfrontend->call<ITestFrontend::pushCommitExpectation>("uẻ");
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("u"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("e"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("r"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        ic->reset();
        ic->surroundingText().setText("reset", 5, 5);
        ic->updateSurroundingText();
        testfrontend->call<ITestFrontend::pushCommitExpectation>("e");
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("e"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        ic->reset();
        ic->surroundingText().setText("", 0, 0);
        ic->updateSurroundingText();
        testfrontend->call<ITestFrontend::pushCommitExpectation>("á");
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("s"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        ic->reset();
        ic->surroundingText().setText("q", 0, 0);
        ic->updateSurroundingText();
        testfrontend->call<ITestFrontend::pushCommitExpectation>("ủe");
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("u"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("e"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("r"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        ic->reset();
        ic->surroundingText().setText("ngả", 4, 4);
        ic->updateSurroundingText();
        testfrontend->call<ITestFrontend::pushCommitExpectation>("a");
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        config.setValueByPath("ModifySurroundingText", "True");
        unikey->setConfig(config);

        ic->reset();
        ic->surroundingText().setText("nga", 3, 3);
        ic->updateSurroundingText();
        testfrontend->call<ITestFrontend::pushCommitExpectation>("ngả");
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("r"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        ic->reset();
        ic->surroundingText().setText("ngả nghieng", 11, 11);
        ic->updateSurroundingText();
        testfrontend->call<ITestFrontend::pushCommitExpectation>("nghiêng");
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("e"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        ic->reset();
        ic->surroundingText().setText("ngả nghieng", 3, 3);
        ic->updateSurroundingText();
        testfrontend->call<ITestFrontend::pushCommitExpectation>("ngá");
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("s"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        ic->reset();
        ic->surroundingText().setText("application", 11, 11);
        ic->updateSurroundingText();
        testfrontend->call<ITestFrontend::pushCommitExpectation>("s");
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("s"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        ic->reset();
        ic->surroundingText().setText("nga", 0, 0);
        ic->updateSurroundingText();
        testfrontend->call<ITestFrontend::pushCommitExpectation>("r");
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("r"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        ic->reset();
        ic->surroundingText().setText("ngả", 4, 4);
        ic->updateSurroundingText();
        testfrontend->call<ITestFrontend::pushCommitExpectation>("s");
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("s"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        instance->deactivate();
    });
}

void testType(Instance *instance) {
    instance->eventDispatcher().schedule([instance]() {
        auto *unikey = instance->addonManager().addon("unikey", true);
        FCITX_ASSERT(unikey);
        auto *testfrontend = instance->addonManager().addon("testfrontend");
        auto uuid =
            testfrontend->call<ITestFrontend::createInputContext>("testapp");
        auto *ic = instance->inputContextManager().findByUUID(uuid);
        ic->focusIn();
        instance->setCurrentInputMethod(ic, "unikey", false);

        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("f"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("0"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("BackSpace"),
                                                    false);
        testfrontend->call<ITestFrontend::pushCommitExpectation>("f");
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        // Exercise UkEngine::pass() beyond MAX_UK_ENGINE (128) with
        // Macro=False.
        RawConfig config;
        config.setValueByPath("InputMode", "Pre-edit");
        config.setValueByPath("InputMethod", "Telex");
        config.setValueByPath("OutputCharset", "XUTF8");
        config.setValueByPath("SpellCheck", "True");
        config.setValueByPath("AutoNonVnRestore", "True");
        config.setValueByPath("Macro", "False");
        config.setValueByPath("ModifySurroundingText", "False");
        unikey->setConfig(config);
        for (int i = 0; i < 140; ++i) {
            testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("1"), false);
        }

        // Exercise UkEngine::restoreKeyStrokes() replay when m_buffer is near
        // full.
        config.setValueByPath("Macro", "True");
        unikey->setConfig(config);
        testfrontend->call<ITestFrontend::pushCommitExpectation>("bà ");
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("b"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        for (int i = 0; i < 63; ++i) {
            testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("s"), false);
            testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("f"), false);
        }
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("space"), false);

        testfrontend->call<ITestFrontend::pushCommitExpectation>(
            std::string(110, 'x') + " ");
        for (int i = 0; i < 110; ++i) {
            testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("x"), false);
        }
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("space"), false);

        std::string expectedRestored = "ba";
        for (int i = 0; i < 10; ++i) {
            expectedRestored += "sf";
        }
        expectedRestored += "l ";
        testfrontend->call<ITestFrontend::pushCommitExpectation>(
            expectedRestored);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("b"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        for (int i = 0; i < 10; ++i) {
            testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("s"), false);
            testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("f"), false);
        }
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("l"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("space"), false);

        // Also test direct Shift+space restoreKeyStrokes() when m_keyCurrent ==
        // 127.
        ic->reset();
        std::string expectedShiftRestore = "ba";
        for (int i = 0; i < 63; ++i) {
            expectedShiftRestore += "sf";
        }
        testfrontend->call<ITestFrontend::pushCommitExpectation>(
            expectedShiftRestore);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("b"), false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("a"), false);
        for (int i = 0; i < 63; ++i) {
            testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("s"), false);
            testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("f"), false);
        }
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Shift+space"),
                                                    false);
        testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"), false);

        FCITX_INFO() << "done";
    });
}

void testDirectCommit(Instance *instance) {
    instance->eventDispatcher().schedule([instance]() {
        auto *unikey = instance->addonManager().addon("unikey", true);
        FCITX_ASSERT(unikey);
        auto *testfrontend = instance->addonManager().addon("testfrontend");
        auto uuid =
            testfrontend->call<ITestFrontend::createInputContext>("testapp");
        auto *ic = instance->inputContextManager().findByUUID(uuid);
        ic->focusIn();
        instance->setCurrentInputMethod(ic, "unikey", false);

        RawConfig config;
        config.setValueByPath("InputMode", "Forward as commit");
        config.setValueByPath("InputMethod", "Telex");
        config.setValueByPath("OutputCharset", "XUTF8");
        config.setValueByPath("Macro", "True");
        unikey->setConfig(config);

        // Every key is committed immediately. The second "a" replaces the
        // committed "a" with a control-H followed by "â" instead of using
        // preedit.
        testfrontend->call<ITestFrontend::pushCommitExpectation>("a");
        testfrontend->call<ITestFrontend::pushCommitExpectation>("\bâ");
        testfrontend->call<ITestFrontend::pushCommitExpectation>(" ");
        for (const char *key : {"a", "a", "space"}) {
            testfrontend->call<ITestFrontend::keyEvent>(uuid, Key(key), false);
        }

        // With Macro=False the consonant fast path must still go through the
        // direct-commit differ; otherwise the already typed "b" is committed a
        // second time as part of "ba".
        config.setValueByPath("Macro", "False");
        unikey->setConfig(config);
        testfrontend->call<ITestFrontend::pushCommitExpectation>("b");
        testfrontend->call<ITestFrontend::pushCommitExpectation>("a");
        testfrontend->call<ITestFrontend::pushCommitExpectation>(" ");
        for (const char *key : {"b", "a", "space"}) {
            testfrontend->call<ITestFrontend::keyEvent>(uuid, Key(key), false);
        }
    });
}

class SimulatedClientIC : public InputContext {
public:
    struct Options {
        std::string frontendName = "ibus";
        std::string programName = "google-chrome";
        bool advertiseSurrounding = true;
        bool sendSurroundingUpdates = true;
        bool ignoreDeleteSurrounding = false;
        bool deferDone = true; // Models Mutter zwp_text_input_v3 defer_done
        bool inlineAutocompleteA = false;
        bool terminal = false;
        bool emptySurroundingHelper = false;
        uint64_t surroundingLagUsec = 0;
        uint64_t forwardKeyDelayUsec = 5000;
    };

    SimulatedClientIC(Instance *instance, Options opts)
        : InputContext(instance->inputContextManager(), opts.programName),
          instance_(instance), opts_(std::move(opts)) {
        CapabilityFlags flags = CapabilityFlag::Preedit;
        if (opts_.advertiseSurrounding) {
            flags |= CapabilityFlag::SurroundingText;
        }
        if (opts_.terminal) {
            flags |= CapabilityFlag::Terminal;
        }
        setCapabilityFlags(flags);
        created();
    }

    ~SimulatedClientIC() override { destroy(); }

    const char *frontend() const override { return opts_.frontendName.c_str(); }

    const std::string &buffer() const { return buffer_; }
    size_t commitOverwrites() const { return commitOverwrites_; }
    size_t forwardedBackspaces() const { return forwardedBackspaces_; }
    size_t forwardedShiftLefts() const { return forwardedShiftLefts_; }
    size_t deleteSurroundingCount() const { return deleteSurroundingCount_; }
    size_t commitsAfterFocusLoss() const { return commitsAfterFocusLoss_; }
    size_t keysAfterFocusLoss() const { return keysAfterFocusLoss_; }

    void setIgnoreDeleteSurrounding(bool ignore) {
        opts_.ignoreDeleteSurrounding = ignore;
    }
    void setInlineAutocompleteA(bool enable) {
        opts_.inlineAutocompleteA = enable;
    }

    void clearBuffer() {
        buffer_.clear();
        cursor_ = 0;
        anchor_ = 0;
        shiftHeld_ = false;
        commitOverwrites_ = 0;
        forwardedBackspaces_ = 0;
        forwardedShiftLefts_ = 0;
        deleteSurroundingCount_ = 0;
        commitsAfterFocusLoss_ = 0;
        keysAfterFocusLoss_ = 0;
        hasPendingCommit_ = false;
        hasPendingDelete_ = false;
        pendingCommit_.clear();
        doneTimer_.reset();
        surroundingTimer_.reset();
        forwardTimers_.clear();
        if (opts_.sendSurroundingUpdates) {
            pushSurroundingNow();
        }
    }

    void moveCaretExternally(const std::string &newText, size_t newCursor) {
        buffer_ = newText;
        cursor_ = newCursor;
        anchor_ = newCursor;
        if (opts_.sendSurroundingUpdates) {
            pushSurroundingNow();
        }
    }

    void sendCharKey(char c, bool sendRelease = true) {
        const bool upper = (c >= 'A' && c <= 'Z');
        if (upper) {
            KeyEvent shiftPress(this, Key(FcitxKey_Shift_L, KeyStates(), 50),
                                false);
            if (!keyEvent(shiftPress)) {
                shiftHeld_ = true;
            }
        }
        Key key(static_cast<KeySym>(static_cast<unsigned char>(c)),
                upper ? KeyStates(KeyState::Shift) : KeyStates(), 0);
        KeyEvent press(this, key, false);
        if (!keyEvent(press)) {
            flushDoneNow();
            insertTextNow(std::string(1, c));
        }
        if (sendRelease) {
            KeyEvent release(this, key, true);
            keyEvent(release);
        }
        if (upper) {
            KeyEvent shiftRel(this, Key(FcitxKey_Shift_L, KeyState::Shift, 50),
                              true);
            if (!keyEvent(shiftRel)) {
                shiftHeld_ = false;
            }
        }
    }

    void sendSpecialKey(KeySym sym, uint32_t code = 0,
                        bool sendRelease = true) {
        Key key(sym, KeyStates(), code);
        KeyEvent press(this, key, false);
        if (!keyEvent(press)) {
            flushDoneNow();
            applyForwardedKey(key, false);
        }
        if (sendRelease) {
            KeyEvent release(this, key, true);
            if (!keyEvent(release)) {
                applyForwardedKey(key, true);
            }
        }
    }

    void setOnCommitCallback(std::function<void(const std::string &)> cb) {
        onCommit_ = std::move(cb);
    }

protected:
    void commitStringImpl(const std::string &text) override {
        if (!hasFocus()) {
            ++commitsAfterFocusLoss_;
        }
        if (opts_.deferDone) {
            if (hasPendingCommit_) {
                ++commitOverwrites_;
            }
            pendingCommit_ = text;
            hasPendingCommit_ = true;
            scheduleDone();
            return;
        }
        insertTextNow(text);
        if (onCommit_) {
            onCommit_(text);
        }
    }

    void deleteSurroundingTextImpl(int offset, unsigned int size) override {
        ++deleteSurroundingCount_;
        if (opts_.deferDone) {
            pendingDeleteOffset_ = offset;
            pendingDeleteSize_ = size;
            hasPendingDelete_ = true;
            scheduleDone();
            return;
        }
        if (!opts_.ignoreDeleteSurrounding) {
            deleteRangeNow(offset, size);
        }
    }

    void forwardKeyImpl(const ForwardKeyEvent &event) override {
        if (!hasFocus()) {
            ++keysAfterFocusLoss_;
        }
        const Key key = event.rawKey();
        const bool isRelease = event.isRelease();
        if (opts_.forwardKeyDelayUsec == 0) {
            applyForwardedKey(key, isRelease);
            return;
        }
        auto timer = instance_->eventLoop().addTimeEvent(
            CLOCK_MONOTONIC, now(CLOCK_MONOTONIC) + opts_.forwardKeyDelayUsec,
            0, [this, key, isRelease](EventSourceTime *, uint64_t) {
                applyForwardedKey(key, isRelease);
                return false;
            });
        forwardTimers_.push_back(std::move(timer));
    }

    void updatePreeditImpl() override {}

private:
    void scheduleDone() {
        if (doneTimer_) {
            return;
        }
        doneTimer_ = instance_->eventLoop().addTimeEvent(
            CLOCK_MONOTONIC, now(CLOCK_MONOTONIC) + 1000, 0,
            [this](EventSourceTime *, uint64_t) {
                doneTimer_.reset();
                applyDone();
                return false;
            });
    }

    void flushDoneNow() {
        if (!doneTimer_) {
            return;
        }
        doneTimer_.reset();
        applyDone();
    }

    void applyDone() {
        const bool hadDelete = hasPendingDelete_;
        const int delOffset = pendingDeleteOffset_;
        const unsigned int delSize = pendingDeleteSize_;
        const bool hadCommit = hasPendingCommit_;
        const std::string commitText = std::move(pendingCommit_);
        hasPendingDelete_ = false;
        hasPendingCommit_ = false;
        pendingCommit_.clear();

        if (hadDelete && !opts_.ignoreDeleteSurrounding) {
            deleteRangeNow(delOffset, delSize);
        }
        if (hadCommit) {
            insertTextNow(commitText);
            if (onCommit_) {
                onCommit_(commitText);
            }
        }
    }

    void deleteRangeNow(int offset, unsigned int size) {
        if (offset > 0 || static_cast<int>(size) + offset < 0) {
            return;
        }
        const size_t minSel = std::min(cursor_, anchor_);
        const size_t maxSel = std::max(cursor_, anchor_);
        const size_t before = static_cast<size_t>(-offset);
        const size_t after = size - before;
        const size_t startChar = before > minSel ? 0 : minSel - before;
        const size_t totalLen = utf8::length(buffer_);
        const size_t endChar = std::min(totalLen, maxSel + after);
        const auto startByte =
            utf8::ncharByteLength(buffer_.begin(), startChar);
        const auto endByte = utf8::ncharByteLength(buffer_.begin(), endChar);
        buffer_.erase(startByte, endByte - startByte);
        cursor_ = startChar;
        anchor_ = startChar;
        scheduleSurroundingUpdate();
    }

    void insertTextNow(const std::string &text) {
        if (opts_.terminal) {
            size_t pos = 0;
            while (pos < text.size()) {
                if (text[pos] == '\b') {
                    if (cursor_ > 0) {
                        const auto startByte =
                            utf8::ncharByteLength(buffer_.begin(), cursor_ - 1);
                        const auto endByte =
                            utf8::ncharByteLength(buffer_.begin(), cursor_);
                        buffer_.erase(startByte, endByte - startByte);
                        --cursor_;
                        anchor_ = cursor_;
                    }
                    ++pos;
                    continue;
                }
                const size_t nextBs = text.find('\b', pos);
                const std::string chunk = text.substr(
                    pos, nextBs == std::string::npos ? std::string::npos
                                                     : nextBs - pos);
                const auto posByte =
                    utf8::ncharByteLength(buffer_.begin(), cursor_);
                buffer_.insert(posByte, chunk);
                cursor_ += utf8::length(chunk);
                anchor_ = cursor_;
                pos = nextBs;
            }
            scheduleSurroundingUpdate();
            return;
        }
        const size_t minSel = std::min(cursor_, anchor_);
        const size_t maxSel = std::max(cursor_, anchor_);
        if (minSel != maxSel) {
            const auto startByte =
                utf8::ncharByteLength(buffer_.begin(), minSel);
            const auto endByte = utf8::ncharByteLength(buffer_.begin(), maxSel);
            buffer_.erase(startByte, endByte - startByte);
            cursor_ = minSel;
            anchor_ = minSel;
        }
        const auto posByte = utf8::ncharByteLength(buffer_.begin(), cursor_);
        buffer_.insert(posByte, text);
        cursor_ += utf8::length(text);
        anchor_ = cursor_;

        if (opts_.inlineAutocompleteA && buffer_ == "a" && cursor_ == 1) {
            buffer_ = "amazon.com";
            cursor_ = 1;
            anchor_ = 10;
        }
        scheduleSurroundingUpdate();
    }

    void applyForwardedKey(const Key &key, bool isRelease) {
        const auto sym = key.sym();
        if (sym == FcitxKey_Shift_L || sym == FcitxKey_Shift_R) {
            shiftHeld_ = !isRelease;
            return;
        }
        if (isRelease) {
            return;
        }
        if (sym == FcitxKey_BackSpace) {
            ++forwardedBackspaces_;
            if (cursor_ != anchor_) {
                const size_t minSel = std::min(cursor_, anchor_);
                const size_t maxSel = std::max(cursor_, anchor_);
                const auto startByte =
                    utf8::ncharByteLength(buffer_.begin(), minSel);
                const auto endByte =
                    utf8::ncharByteLength(buffer_.begin(), maxSel);
                buffer_.erase(startByte, endByte - startByte);
                cursor_ = minSel;
                anchor_ = minSel;
            } else if (cursor_ > 0) {
                const auto startByte =
                    utf8::ncharByteLength(buffer_.begin(), cursor_ - 1);
                const auto endByte =
                    utf8::ncharByteLength(buffer_.begin(), cursor_);
                buffer_.erase(startByte, endByte - startByte);
                --cursor_;
                anchor_ = cursor_;
            }
            scheduleSurroundingUpdate();
        } else if (sym == FcitxKey_Left) {
            const bool withShift =
                shiftHeld_ || key.states().test(KeyState::Shift);
            if (withShift) {
                ++forwardedShiftLefts_;
            }
            if (cursor_ > 0) {
                --cursor_;
                if (!withShift) {
                    anchor_ = cursor_;
                }
            }
            scheduleSurroundingUpdate();
        } else if (sym == FcitxKey_Return || sym == FcitxKey_KP_Enter) {
            insertTextNow("\n");
        }
    }

    void pushSurroundingNow() {
        if (opts_.emptySurroundingHelper) {
            surroundingText().setText("", 0, 0);
        } else {
            surroundingText().setText(buffer_,
                                      static_cast<unsigned int>(cursor_),
                                      static_cast<unsigned int>(anchor_));
        }
        updateSurroundingText();
    }

    void scheduleSurroundingUpdate() {
        if (!opts_.sendSurroundingUpdates) {
            return;
        }
        if (opts_.surroundingLagUsec == 0) {
            pushSurroundingNow();
            return;
        }
        const std::string snapText =
            opts_.emptySurroundingHelper ? std::string() : buffer_;
        const size_t snapCursor = opts_.emptySurroundingHelper ? 0 : cursor_;
        const size_t snapAnchor = opts_.emptySurroundingHelper ? 0 : anchor_;
        surroundingTimer_ = instance_->eventLoop().addTimeEvent(
            CLOCK_MONOTONIC, now(CLOCK_MONOTONIC) + opts_.surroundingLagUsec, 0,
            [this, snapText, snapCursor, snapAnchor](EventSourceTime *,
                                                     uint64_t) {
                surroundingText().setText(
                    snapText, static_cast<unsigned int>(snapCursor),
                    static_cast<unsigned int>(snapAnchor));
                updateSurroundingText();
                return false;
            });
    }

    Instance *instance_;
    Options opts_;
    std::string buffer_;
    size_t cursor_ = 0;
    size_t anchor_ = 0;
    bool shiftHeld_ = false;
    size_t commitOverwrites_ = 0;
    size_t forwardedBackspaces_ = 0;
    size_t forwardedShiftLefts_ = 0;
    size_t deleteSurroundingCount_ = 0;
    size_t commitsAfterFocusLoss_ = 0;
    size_t keysAfterFocusLoss_ = 0;
    bool hasPendingCommit_ = false;
    std::string pendingCommit_;
    bool hasPendingDelete_ = false;
    int pendingDeleteOffset_ = 0;
    unsigned int pendingDeleteSize_ = 0;
    std::unique_ptr<EventSourceTime> doneTimer_;
    std::unique_ptr<EventSourceTime> surroundingTimer_;
    std::vector<std::unique_ptr<EventSourceTime>> forwardTimers_;
    std::function<void(const std::string &)> onCommit_;
};

struct AsyncStepRunner {
    struct Step {
        uint64_t delayUsec;
        std::function<void()> action;
    };

    Instance *instance;
    std::deque<Step> steps;
    std::unique_ptr<EventSourceTime> timer;

    void add(uint64_t delayUsec, std::function<void()> action) {
        steps.push_back(Step{delayUsec, std::move(action)});
    }

    void start() { scheduleNext(); }

    void scheduleNext() {
        if (steps.empty()) {
            instance->eventDispatcher().detach();
            instance->exit();
            return;
        }
        auto next = std::move(steps.front());
        steps.pop_front();
        timer = instance->eventLoop().addTimeEvent(
            CLOCK_MONOTONIC, now(CLOCK_MONOTONIC) + next.delayUsec, 0,
            [this, action = std::move(next.action)](EventSourceTime *,
                                                    uint64_t) {
                action();
                scheduleNext();
                return false;
            });
    }
};

void testDirectCommitCorrectionDelay(Instance *instance,
                                     std::shared_ptr<AsyncStepRunner> &runner) {
    instance->eventDispatcher().schedule([instance, &runner]() {
        auto *unikey = instance->addonManager().addon("unikey", true);
        FCITX_ASSERT(unikey);
        auto *testfrontend = instance->addonManager().addon("testfrontend");
        auto uuid = testfrontend->call<ITestFrontend::createInputContext>(
            "google-chrome");
        auto *ic = instance->inputContextManager().findByUUID(uuid);
        ic->focusIn();
        instance->setCurrentInputMethod(ic, "unikey", false);

        RawConfig config;
        config.setValueByPath("InputMode", "ForwardKeyEvent I (BackSpace)");
        config.setValueByPath("InputMethod", "Telex");
        config.setValueByPath("OutputCharset", "XUTF8");
        config.setValueByPath("Macro", "False");
        config.setValueByPath("SpellCheck", "True");
        config.setValueByPath("AutoNonVnRestore", "True");
        unikey->setConfig(config);

        // Multi-character browser correction with a queued word-break key must
        // coalesce the replacement and trailing space into a single commit so
        // Wayland text-input-v3 / Mutter cannot overwrite "óa" with " ".
        for (const char *expect : {"h", "o", "a", " ", "óa "}) {
            testfrontend->call<ITestFrontend::pushCommitExpectation>(expect);
        }
        for (const char *key : {"h", "o", "a", "s", "space"}) {
            testfrontend->call<ITestFrontend::keyEvent>(uuid, Key(key), false);
        }
        // Spurious client reset mid-correction must NOT rush or drop it.
        ic->reset();

        runner = std::make_shared<AsyncStepRunner>();
        runner->instance = instance;

        // Shared storage for simulated ICs kept alive across async steps.
        auto mutterIc = std::make_shared<std::unique_ptr<SimulatedClientIC>>();
        auto gtkIc = std::make_shared<std::unique_ptr<SimulatedClientIC>>();
        auto brokenIc = std::make_shared<std::unique_ptr<SimulatedClientIC>>();
        auto shiftIc = std::make_shared<std::unique_ptr<SimulatedClientIC>>();
        auto focusIc = std::make_shared<std::unique_ptr<SimulatedClientIC>>();
        auto gnomeShellIc =
            std::make_shared<std::unique_ptr<SimulatedClientIC>>();
        auto termIc = std::make_shared<std::unique_ptr<SimulatedClientIC>>();
        auto electronGtkIc =
            std::make_shared<std::unique_ptr<SimulatedClientIC>>();
        auto electronWlIc =
            std::make_shared<std::unique_ptr<SimulatedClientIC>>();
        auto laggedIc = std::make_shared<std::unique_ptr<SimulatedClientIC>>();
        auto xtermIc = std::make_shared<std::unique_ptr<SimulatedClientIC>>();

        const std::string problemTelex =
            "dduowcj lieen ddooir hoawcj chuwx vowis daaus vuwaf naxy hoas maf "
            "caau treen ddang looix gox ddos ";
        const std::string problemExpected =
            "được liên đổi hoặc chữ với dấu vừa nãy hóa mà câu trên đang lỗi "
            "gõ đó ";

        auto enqueueTyping =
            [&runner](
                std::shared_ptr<std::unique_ptr<SimulatedClientIC>> icHolder,
                const std::string &keys, uint64_t intervalUsec,
                bool resetOnDiacritic = false) {
                for (size_t i = 0; i < keys.size(); ++i) {
                    char c = keys[i];
                    runner->add(i == 0 ? 1000 : intervalUsec,
                                [icHolder, c, resetOnDiacritic]() {
                                    (*icHolder)->sendCharKey(c, true);
                                    if (resetOnDiacritic &&
                                        (c == 's' || c == 'f' || c == 'r' ||
                                         c == 'x' || c == 'j' || c == 'w' ||
                                         c == 'd' || c == 'e' || c == 'a')) {
                                        (*icHolder)->reset();
                                    }
                                });
                }
            };

        // 1A. GNOME Wayland Mutter text-input-v3 (frontend="ibus") with
        // SurroundingText mode (default): zero BackSpace, zero commit
        // overwrites, instant atomic replacement + fast bursts + mid-word
        // reset.
        runner->add(140000, [instance, unikey, mutterIc]() {
            RawConfig cfg;
            cfg.setValueByPath("InputMode", "Surrounding Text");
            cfg.setValueByPath("InputMethod", "Telex");
            cfg.setValueByPath("OutputCharset", "XUTF8");
            cfg.setValueByPath("Macro", "True");
            cfg.setValueByPath("SpellCheck", "True");
            cfg.setValueByPath("AutoNonVnRestore", "True");
            unikey->setConfig(cfg);

            SimulatedClientIC::Options opts;
            opts.frontendName = "ibus";
            opts.programName = "google-chrome";
            opts.advertiseSurrounding = true;
            opts.sendSurroundingUpdates = true;
            opts.deferDone = true;
            opts.surroundingLagUsec = 3000;
            *mutterIc = std::make_unique<SimulatedClientIC>(instance, opts);
            (*mutterIc)->focusIn();
            instance->setCurrentInputMethod(mutterIc->get(), "unikey", false);
        });
        // Normal typing speed with surrounding lag + spurious resets.
        enqueueTyping(mutterIc, problemTelex, 12000, /*resetOnDiacritic=*/true);
        // Ultra-fast burst typing (2ms/key — triggers WaitSurrounding +
        // coalesced flushWithLeadingDelete) + Shift uppercase!
        enqueueTyping(mutterIc, "Hoas Hocj DDuowcj Treen ", 2000, true);
        runner->add(100000, [mutterIc, problemExpected]() {
            const std::string expected = problemExpected + "Hóa Học Được Trên ";
            FCITX_ASSERT((*mutterIc)->buffer() == expected)
                << "Mutter SurroundingText got: [" << (*mutterIc)->buffer()
                << "] expected: [" << expected << "]";
            FCITX_ASSERT((*mutterIc)->commitOverwrites() == 0)
                << "Mutter commit_string overwrites: "
                << (*mutterIc)->commitOverwrites();
            FCITX_ASSERT((*mutterIc)->forwardedBackspaces() == 0)
                << "Expected atomic deleteSurroundingText, got BackSpaces: "
                << (*mutterIc)->forwardedBackspaces();
            FCITX_ASSERT((*mutterIc)->deleteSurroundingCount() > 0);
        });

        // 1B. Mutter text-input-v3 in ForwardKeyEventI mode with 0ms burst
        // typing and mid-correction Reset: must coalesce commits so Mutter
        // NEVER overwrites a replacement with the next character/space!
        runner->add(5000, [unikey, mutterIc]() {
            RawConfig cfg;
            cfg.setValueByPath("InputMode", "ForwardKeyEvent I (BackSpace)");
            cfg.setValueByPath("InputMethod", "Telex");
            cfg.setValueByPath("OutputCharset", "XUTF8");
            cfg.setValueByPath("Macro", "True");
            cfg.setValueByPath("SpellCheck", "True");
            cfg.setValueByPath("AutoNonVnRestore", "True");
            unikey->setConfig(cfg);
            (*mutterIc)->clearBuffer();
        });
        enqueueTyping(mutterIc, problemTelex, 1000, /*resetOnDiacritic=*/true);
        runner->add(150000, [mutterIc, problemExpected]() {
            FCITX_ASSERT((*mutterIc)->buffer() == problemExpected)
                << "Mutter ForwardKeyEventI got: [" << (*mutterIc)->buffer()
                << "] expected: [" << problemExpected << "]";
            FCITX_ASSERT((*mutterIc)->commitOverwrites() == 0)
                << "Mutter ForwardKeyEventI commit overwrites: "
                << (*mutterIc)->commitOverwrites();
        });

        // 1C. External cursor move (mouse click without Reset in Wayland
        // direct-commit mode): typing "s" after moving caret must NOT edit old
        // word.
        runner->add(5000, [unikey, mutterIc]() {
            RawConfig cfg;
            cfg.setValueByPath("InputMode", "Surrounding Text");
            cfg.setValueByPath("InputMethod", "Telex");
            cfg.setValueByPath("OutputCharset", "XUTF8");
            unikey->setConfig(cfg);
            (*mutterIc)->clearBuffer();
            (*mutterIc)->sendCharKey('h', true);
            (*mutterIc)->sendCharKey('o', true);
            (*mutterIc)->sendCharKey('a', true);
        });
        runner->add(230000, [mutterIc]() {
            (*mutterIc)->moveCaretExternally("hello ", 6);
            (*mutterIc)->sendCharKey('s', true);
        });
        runner->add(20000, [mutterIc]() {
            FCITX_ASSERT((*mutterIc)->buffer() == "hello s")
                << "Mouse caret move got: [" << (*mutterIc)->buffer() << "]";
            (*mutterIc)->focusOut();
            mutterIc->reset();
        });

        // 2. Chrome GTK3 / XWayland simulator (NO surrounding text, sync
        // commit + 5ms async BackSpace queue modeling fcitx5-gtk#46, Omnibox
        // inline autocomplete, and Reset -> FocusOut -> FocusIn bounce!).
        runner->add(5000, [instance, unikey, gtkIc]() {
            RawConfig cfg;
            cfg.setValueByPath("InputMode", "Surrounding Text");
            cfg.setValueByPath("InputMethod", "Telex");
            cfg.setValueByPath("OutputCharset", "XUTF8");
            cfg.setValueByPath("Macro", "True");
            cfg.setValueByPath("SpellCheck", "True");
            cfg.setValueByPath("AutoNonVnRestore", "True");
            unikey->setConfig(cfg);

            SimulatedClientIC::Options opts;
            opts.frontendName = "dbus";
            opts.programName = "google-chrome";
            opts.advertiseSurrounding = true;
            opts.sendSurroundingUpdates = false;
            opts.deferDone = false;
            opts.inlineAutocompleteA = true;
            opts.forwardKeyDelayUsec = 5000;
            *gtkIc = std::make_unique<SimulatedClientIC>(instance, opts);
            (*gtkIc)->focusIn();
            instance->setCurrentInputMethod(gtkIc->get(), "unikey", false);
            // 2A. Omnibox inline autocomplete: "a" -> "a[mazon.com]", second
            // "a" must replace both "a" and "[mazon.com]" with "â"!
            (*gtkIc)->sendCharKey('a', true);
        });
        runner->add(20000, [gtkIc]() { (*gtkIc)->sendCharKey('a', true); });
        runner->add(100000, [gtkIc]() {
            FCITX_ASSERT((*gtkIc)->buffer() == "â")
                << "Chrome GTK Omnibox autocomplete got: ["
                << (*gtkIc)->buffer() << "]";
            // End the word from 2A before starting 2B cleanly.
            (*gtkIc)->sendCharKey(' ', true);
            // 2B. Mid-correction Reset + FocusOut + FocusIn bounce (exact
            // Chromium InputMethodContextImplGtk::Reset() behavior!).
            (*gtkIc)->clearBuffer();
            (*gtkIc)->sendCharKey('h', true);
            (*gtkIc)->sendCharKey('o', true);
            (*gtkIc)->sendCharKey('a', true);
            (*gtkIc)->sendCharKey('s', true);
            // Simulate Chromium GTK Reset bounce during pending correction!
            (*gtkIc)->reset();
            (*gtkIc)->focusOut();
            (*gtkIc)->focusIn();
            (*gtkIc)->sendCharKey(' ', true);
            (*gtkIc)->sendCharKey('m', true);
            (*gtkIc)->sendCharKey('a', true);
            (*gtkIc)->sendCharKey('f', true);
            (*gtkIc)->sendCharKey(' ', true);
        });
        runner->add(120000, [gtkIc]() {
            FCITX_ASSERT((*gtkIc)->buffer() == "hóa mà ")
                << "Chrome GTK Reset bounce got: [" << (*gtkIc)->buffer()
                << "]";
            (*gtkIc)->clearBuffer();
        });
        // 2C. Full problem Vietnamese paragraph + uppercase Shift + queued
        // BackSpace + Enter between words on Chrome GTK3 async key queue!
        enqueueTyping(gtkIc, problemTelex, 2000, false);
        runner->add(120000, [gtkIc]() {
            // Test queued BackSpace inside a pending correction: "hoas" + BS +
            // "i " -> "hói "
            (*gtkIc)->sendCharKey('h', true);
            (*gtkIc)->sendCharKey('o', true);
            (*gtkIc)->sendCharKey('a', true);
            (*gtkIc)->sendCharKey('s', true);
            (*gtkIc)->sendSpecialKey(FcitxKey_BackSpace, 22, true);
            (*gtkIc)->sendCharKey('i', true);
            (*gtkIc)->sendCharKey(' ', true);
            // Test Enter between two words in a single burst: "hoas\nmaf"
            (*gtkIc)->sendCharKey('h', true);
            (*gtkIc)->sendCharKey('o', true);
            (*gtkIc)->sendCharKey('a', true);
            (*gtkIc)->sendCharKey('s', true);
            (*gtkIc)->sendSpecialKey(FcitxKey_Return, 36, true);
            (*gtkIc)->sendCharKey('m', true);
            (*gtkIc)->sendCharKey('a', true);
            (*gtkIc)->sendCharKey('f', true);
        });
        runner->add(150000, [gtkIc, problemExpected]() {
            const std::string expected = problemExpected + "hói hóa\nmà";
            FCITX_ASSERT((*gtkIc)->buffer() == expected)
                << "Chrome GTK full paragraph got: [" << (*gtkIc)->buffer()
                << "] expected: [" << expected << "]";
            (*gtkIc)->focusOut();
            gtkIc->reset();
        });

        // 3. Runtime self-verification against a client that sends valid
        // surroundingText yet silently ignores deleteSurroundingText!
        runner->add(5000, [instance, unikey, brokenIc]() {
            RawConfig cfg;
            cfg.setValueByPath("InputMode", "Surrounding Text");
            cfg.setValueByPath("InputMethod", "Telex");
            cfg.setValueByPath("OutputCharset", "XUTF8");
            unikey->setConfig(cfg);

            SimulatedClientIC::Options opts;
            opts.frontendName = "ibus";
            opts.programName = "broken-client";
            opts.advertiseSurrounding = true;
            opts.sendSurroundingUpdates = true;
            opts.ignoreDeleteSurrounding = true;
            opts.deferDone = false;
            opts.forwardKeyDelayUsec = 5000;
            *brokenIc = std::make_unique<SimulatedClientIC>(instance, opts);
            (*brokenIc)->focusIn();
            instance->setCurrentInputMethod(brokenIc->get(), "unikey", false);
            (*brokenIc)->sendCharKey('a', true);
            (*brokenIc)->sendCharKey('a', true);
            (*brokenIc)->sendCharKey(' ', true);
        });
        runner->add(30000, [brokenIc]() {
            // First word detected that deleteSurroundingText was ignored.
            FCITX_ASSERT((*brokenIc)->buffer() == "aâ ")
                << "Broken client first word: [" << (*brokenIc)->buffer()
                << "]";
            // Subsequent words must automatically fall back to BackSpace and
            // come out completely correct!
            for (char c : std::string("hoas dduowcj treen ")) {
                (*brokenIc)->sendCharKey(c, true);
            }
        });
        runner->add(140000, [brokenIc]() {
            FCITX_ASSERT((*brokenIc)->buffer() == "aâ hóa được trên ")
                << "Broken client fallback got: [" << (*brokenIc)->buffer()
                << "]";
            (*brokenIc)->focusOut();
            brokenIc->reset();
        });

        // 4. ForwardKeyEventII (Shift+Left) in browser: must NOT be overridden
        // by browserCleanup_ and must clean up leftover selection when queued
        // BackSpace erases pendingCommit_ completely.
        runner->add(5000, [instance, unikey, shiftIc]() {
            RawConfig cfg;
            cfg.setValueByPath("InputMode", "ForwardKeyEvent II (Shift+Left)");
            cfg.setValueByPath("InputMethod", "Telex");
            cfg.setValueByPath("OutputCharset", "XUTF8");
            unikey->setConfig(cfg);

            SimulatedClientIC::Options opts;
            opts.frontendName = "dbus";
            opts.programName = "google-chrome";
            opts.advertiseSurrounding = false;
            opts.sendSurroundingUpdates = false;
            opts.deferDone = false;
            opts.forwardKeyDelayUsec = 5000;
            *shiftIc = std::make_unique<SimulatedClientIC>(instance, opts);
            (*shiftIc)->focusIn();
            instance->setCurrentInputMethod(shiftIc->get(), "unikey", false);
            for (char c : std::string("hoas dduowcj ")) {
                (*shiftIc)->sendCharKey(c, true);
            }
        });
        runner->add(140000, [shiftIc]() {
            FCITX_ASSERT((*shiftIc)->buffer() == "hóa được ")
                << "ForwardKeyEventII got: [" << (*shiftIc)->buffer() << "]";
            FCITX_ASSERT((*shiftIc)->forwardedShiftLefts() > 0);
            // Queued BackSpace erasing pending "â" must delete selected "a".
            (*shiftIc)->clearBuffer();
            (*shiftIc)->sendCharKey('a', true);
            (*shiftIc)->sendCharKey('a', true);
            (*shiftIc)->sendSpecialKey(FcitxKey_BackSpace, 22, true);
        });
        runner->add(120000, [shiftIc]() {
            FCITX_ASSERT((*shiftIc)->buffer().empty())
                << "ForwardKeyEventII empty-commit cleanup got: ["
                << (*shiftIc)->buffer() << "]";
            (*shiftIc)->focusOut();
            shiftIc->reset();
        });

        // 5. Real FocusOut without FocusIn mid-correction: must abort cleanly
        // without injecting BackSpaces or commits after focus is lost.
        runner->add(5000, [instance, unikey, focusIc]() {
            RawConfig cfg;
            cfg.setValueByPath("InputMode", "ForwardKeyEvent I (BackSpace)");
            cfg.setValueByPath("InputMethod", "Telex");
            cfg.setValueByPath("OutputCharset", "XUTF8");
            unikey->setConfig(cfg);

            SimulatedClientIC::Options opts;
            opts.frontendName = "dbus";
            opts.programName = "testapp";
            opts.advertiseSurrounding = false;
            opts.sendSurroundingUpdates = false;
            opts.deferDone = false;
            opts.forwardKeyDelayUsec = 5000;
            *focusIc = std::make_unique<SimulatedClientIC>(instance, opts);
            (*focusIc)->focusIn();
            instance->setCurrentInputMethod(focusIc->get(), "unikey", false);
            (*focusIc)->sendCharKey('a', true);
            (*focusIc)->sendCharKey('a', true);
            (*focusIc)->sendCharKey('b', true);
            (*focusIc)->focusOut();
        });
        runner->add(120000, [focusIc]() {
            FCITX_ASSERT((*focusIc)->commitsAfterFocusLoss() == 0)
                << "Leaked commits after real FocusOut: "
                << (*focusIc)->commitsAfterFocusLoss();
            FCITX_ASSERT((*focusIc)->keysAfterFocusLoss() == 0)
                << "Leaked keys after real FocusOut: "
                << (*focusIc)->keysAfterFocusLoss();
            FCITX_ASSERT((*focusIc)->buffer() == "a")
                << "Unexpected buffer after real FocusOut: ["
                << (*focusIc)->buffer() << "]";
            focusIc->reset();
        });

        // 6. Shared GNOME Shell IC ("gnome-shell"): window switching must reset
        // per-app surrounding-delete fallback, Wayland Omnibox selection must
        // clean up autocomplete even without CapabilityFlag::Url, plus
        // multi-BackSpace, tone-shifting BackSpace, AutoNonVnRestore, and VNI.
        runner->add(5000, [instance, unikey, gnomeShellIc]() {
            RawConfig cfg;
            cfg.setValueByPath("InputMode", "Surrounding Text");
            cfg.setValueByPath("InputMethod", "Telex");
            cfg.setValueByPath("OutputCharset", "XUTF8");
            cfg.setValueByPath("SpellCheck", "True");
            cfg.setValueByPath("AutoNonVnRestore", "True");
            unikey->setConfig(cfg);

            SimulatedClientIC::Options opts;
            opts.frontendName = "ibus";
            opts.programName = "gnome-shell";
            opts.advertiseSurrounding = true;
            opts.sendSurroundingUpdates = true;
            opts.ignoreDeleteSurrounding = true;
            opts.deferDone = true;
            opts.surroundingLagUsec = 2000;
            opts.forwardKeyDelayUsec = 5000;
            *gnomeShellIc = std::make_unique<SimulatedClientIC>(instance, opts);
            (*gnomeShellIc)->focusIn();
            instance->setCurrentInputMethod(gnomeShellIc->get(), "unikey",
                                            false);
        });
        // 6A. Broken window sends surrounding text yet ignores
        // deleteSurroundingText -> self-verification detects it.
        enqueueTyping(gnomeShellIc, "aa ", 10000, false);
        runner->add(40000, [gnomeShellIc]() {
            FCITX_ASSERT((*gnomeShellIc)->buffer() == "aâ ")
                << "GNOME Shell window 1 got: [" << (*gnomeShellIc)->buffer()
                << "]";
            // 6B. Switch to working Wayland window on the same gnome-shell IC.
            (*gnomeShellIc)->focusOut();
            (*gnomeShellIc)->setIgnoreDeleteSurrounding(false);
            (*gnomeShellIc)->clearBuffer();
            (*gnomeShellIc)->focusIn();
        });
        enqueueTyping(gnomeShellIc, "hoas dduowcj ", 10000, false);
        runner->add(60000, [gnomeShellIc]() {
            FCITX_ASSERT((*gnomeShellIc)->buffer() == "hóa được ")
                << "GNOME Shell window 2 got: [" << (*gnomeShellIc)->buffer()
                << "]";
            FCITX_ASSERT((*gnomeShellIc)->forwardedBackspaces() == 0)
                << "Window 2 should regain atomic SurroundingText, got BS: "
                << (*gnomeShellIc)->forwardedBackspaces();
            FCITX_ASSERT((*gnomeShellIc)->deleteSurroundingCount() > 0);
            FCITX_ASSERT((*gnomeShellIc)->commitOverwrites() == 0);
            // 6C. Wayland Omnibox inline autocomplete (cursor != anchor) on
            // gnome-shell IC without CapabilityFlag::Url.
            (*gnomeShellIc)->focusOut();
            (*gnomeShellIc)->setInlineAutocompleteA(true);
            (*gnomeShellIc)->clearBuffer();
            (*gnomeShellIc)->focusIn();
            (*gnomeShellIc)->sendCharKey('a', true);
        });
        runner->add(20000, [gnomeShellIc]() {
            (*gnomeShellIc)->sendCharKey('a', true);
        });
        runner->add(100000, [gnomeShellIc, unikey]() {
            FCITX_ASSERT((*gnomeShellIc)->buffer() == "â")
                << "GNOME Shell Wayland Omnibox got: ["
                << (*gnomeShellIc)->buffer() << "]";
            (*gnomeShellIc)->focusOut();
            (*gnomeShellIc)->setInlineAutocompleteA(false);
            (*gnomeShellIc)->focusIn();
            (*gnomeShellIc)->clearBuffer();

            // 6D. Multi-BackSpace erasing past replayBatch_ into keptPrefix_
            // during WaitSurrounding ("hoas" + BS x 3 -> "").
            (*gnomeShellIc)->sendCharKey('h', true);
            (*gnomeShellIc)->sendCharKey('o', true);
            (*gnomeShellIc)->sendCharKey('a', true);
            (*gnomeShellIc)->sendCharKey('s', true);
            (*gnomeShellIc)->sendSpecialKey(FcitxKey_BackSpace, 22, true);
            (*gnomeShellIc)->sendSpecialKey(FcitxKey_BackSpace, 22, true);
            (*gnomeShellIc)->sendSpecialKey(FcitxKey_BackSpace, 22, true);
            (void)unikey;
        });
        runner->add(80000, [gnomeShellIc, unikey]() {
            FCITX_ASSERT((*gnomeShellIc)->buffer().empty())
                << "Multi-BS into keptPrefix got: ["
                << (*gnomeShellIc)->buffer() << "]";
            // Tone-shifting BackSpace ("hoàn" + BS -> "hòa" when
            // ModernStyle=False), plus AutoNonVnRestore ("fix ", "word ",
            // "case\n").
            RawConfig cfg;
            cfg.setValueByPath("InputMode", "Surrounding Text");
            cfg.setValueByPath("InputMethod", "Telex");
            cfg.setValueByPath("OutputCharset", "XUTF8");
            cfg.setValueByPath("ModernStyle", "False");
            cfg.setValueByPath("SpellCheck", "True");
            cfg.setValueByPath("AutoNonVnRestore", "True");
            unikey->setConfig(cfg);
        });
        enqueueTyping(gnomeShellIc, "hoanf", 10000, false);
        runner->add(20000, [gnomeShellIc]() {
            FCITX_ASSERT((*gnomeShellIc)->buffer() == "hoàn")
                << "hoàn got: [" << (*gnomeShellIc)->buffer() << "]";
            (*gnomeShellIc)->sendSpecialKey(FcitxKey_BackSpace, 22, true);
        });
        runner->add(30000, [gnomeShellIc]() {
            FCITX_ASSERT((*gnomeShellIc)->buffer() == "hòa")
                << "Tone-shifting BS got: [" << (*gnomeShellIc)->buffer()
                << "]";
            (*gnomeShellIc)->sendCharKey(' ', true);
        });
        enqueueTyping(gnomeShellIc, "fix word case", 8000, false);
        runner->add(20000, [gnomeShellIc]() {
            (*gnomeShellIc)->sendSpecialKey(FcitxKey_Return, 36, true);
        });
        runner->add(40000, [gnomeShellIc, unikey]() {
            FCITX_ASSERT((*gnomeShellIc)->buffer() == "hòa fix word case\n")
                << "AutoNonVnRestore direct-commit got: ["
                << (*gnomeShellIc)->buffer() << "]";
            // VNI direct-commit test.
            RawConfig cfg;
            cfg.setValueByPath("InputMode", "Surrounding Text");
            cfg.setValueByPath("InputMethod", "VNI");
            cfg.setValueByPath("OutputCharset", "XUTF8");
            cfg.setValueByPath("ModernStyle", "False");
            unikey->setConfig(cfg);
            (*gnomeShellIc)->clearBuffer();
        });
        enqueueTyping(gnomeShellIc, "hoa1 d9uo7c5 ", 8000, false);
        runner->add(50000, [gnomeShellIc]() {
            FCITX_ASSERT((*gnomeShellIc)->buffer() == "hóa được ")
                << "VNI direct-commit got: [" << (*gnomeShellIc)->buffer()
                << "]";
            FCITX_ASSERT((*gnomeShellIc)->commitOverwrites() == 0);
            (*gnomeShellIc)->focusOut();
            gnomeShellIc->reset();
        });

        // 7. Terminal on Mutter (SmartInputMode -> ForwardAsCommit): 1ms burst
        // typing must produce 0 commit overwrites, and /slash + sudo password
        // protection must work in order.
        runner->add(5000, [instance, unikey, termIc]() {
            RawConfig cfg;
            cfg.setValueByPath("InputMode", "Surrounding Text");
            cfg.setValueByPath("SmartInputMode", "True");
            cfg.setValueByPath("InputMethod", "Telex");
            cfg.setValueByPath("OutputCharset", "XUTF8");
            cfg.setValueByPath("SpellCheck", "True");
            cfg.setValueByPath("AutoNonVnRestore", "True");
            unikey->setConfig(cfg);

            SimulatedClientIC::Options opts;
            opts.frontendName = "ibus";
            opts.programName = "gnome-terminal";
            opts.advertiseSurrounding = false;
            opts.sendSurroundingUpdates = false;
            opts.deferDone = true;
            opts.terminal = true;
            opts.forwardKeyDelayUsec = 0;
            *termIc = std::make_unique<SimulatedClientIC>(instance, opts);
            (*termIc)->focusIn();
            instance->setCurrentInputMethod(termIc->get(), "unikey", false);
        });
        enqueueTyping(termIc, "dduowcj hoas treen ", 1000, false);
        runner->add(50000, [termIc]() {
            FCITX_ASSERT((*termIc)->buffer() == "được hóa trên ")
                << "Terminal Mutter burst got: [" << (*termIc)->buffer() << "]";
            FCITX_ASSERT((*termIc)->commitOverwrites() == 0)
                << "Terminal Mutter commit overwrites: "
                << (*termIc)->commitOverwrites();
            (*termIc)->clearBuffer();
            // /slash command protection: "/hoas\n" stays literal "/hoas\n".
            for (char c : std::string("/hoas")) {
                (*termIc)->sendCharKey(c, true);
            }
            (*termIc)->sendSpecialKey(FcitxKey_Return, 36, true);
            // sudo password protection: "sudo ls\n" enters secure mode so
            // "hoas\n" stays literal "hoas\n".
            for (char c : std::string("sudo ls")) {
                (*termIc)->sendCharKey(c, true);
            }
            (*termIc)->sendSpecialKey(FcitxKey_Return, 36, true);
            for (char c : std::string("hoas")) {
                (*termIc)->sendCharKey(c, true);
            }
            (*termIc)->sendSpecialKey(FcitxKey_Return, 36, true);
        });
        runner->add(60000, [termIc]() {
            FCITX_ASSERT((*termIc)->buffer() == "/hoas\nsudo ls\nhoas\n")
                << "Terminal slash/sudo protection got: ["
                << (*termIc)->buffer() << "]";
            (*termIc)->focusOut();
            termIc->reset();
        });

        // 8. Electron / Antigravity editor regression tests:
        //    8A. XWayland GTK3 (no surrounding text) firing Reset -> FocusOut
        //        -> FocusIn bounce after normal commits while waiting_ == false
        //        (previously produced "tất car ba đojtư vaf không chuaưf...").
        //    8B. Ozone-Wayland (Mutter + lagged surrounding text) firing Reset
        //        -> FocusOut -> FocusIn bounce after normal commits.
        //    8C. Direct-commit post-BackSpace word rebuild ("a " + BS + "a" ->
        //        "â", "hoa " + BS + "s" -> "hóa", "hoa " + BS + BS + "o" ->
        //        "hô", etc.) on both surrounding-text and no-surrounding-text
        //        clients.
        const std::string antigravityTelex =
            "lamf ddaayf ddur taats car ba ddojtw vaf khoong chuawf ddojtw "
            "naof ";
        const std::string antigravityExpected =
            "làm đầy đủ tất cả ba đợt và không chừa đợt nào ";

        auto enqueueTypingWithBounce =
            [&runner](
                std::shared_ptr<std::unique_ptr<SimulatedClientIC>> icHolder,
                const std::string &keys, uint64_t intervalUsec) {
                for (size_t i = 0; i < keys.size(); ++i) {
                    char c = keys[i];
                    runner->add(i == 0 ? 1000 : intervalUsec, [icHolder, c]() {
                        (*icHolder)->sendCharKey(c, true);
                        // Simulate Electron/Chromium Reset -> FocusOut ->
                        // FocusIn bounce right after normal vowel/letter
                        // commits when waiting_ == false.
                        if (c == 'a' || c == 'o' || c == 't' || c == 'u') {
                            (*icHolder)->reset();
                            (*icHolder)->focusOut();
                            (*icHolder)->focusIn();
                        }
                    });
                }
            };

        runner->add(5000, [instance, unikey, electronGtkIc]() {
            RawConfig cfg;
            cfg.setValueByPath("InputMode", "Surrounding Text");
            cfg.setValueByPath("InputMethod", "Telex");
            cfg.setValueByPath("OutputCharset", "XUTF8");
            cfg.setValueByPath("SpellCheck", "True");
            cfg.setValueByPath("AutoNonVnRestore", "True");
            unikey->setConfig(cfg);

            SimulatedClientIC::Options opts;
            opts.frontendName = "dbus";
            opts.programName = "antigravity";
            opts.advertiseSurrounding = false;
            opts.sendSurroundingUpdates = false;
            opts.deferDone = false;
            opts.forwardKeyDelayUsec = 5000;
            *electronGtkIc =
                std::make_unique<SimulatedClientIC>(instance, opts);
            (*electronGtkIc)->focusIn();
            instance->setCurrentInputMethod(electronGtkIc->get(), "unikey",
                                            false);
        });
        enqueueTypingWithBounce(electronGtkIc, antigravityTelex, 8000);
        runner->add(120000, [electronGtkIc, antigravityExpected]() {
            FCITX_ASSERT((*electronGtkIc)->buffer() == antigravityExpected)
                << "Electron GTK bounce got: [" << (*electronGtkIc)->buffer()
                << "] expected: [" << antigravityExpected << "]";
            // 8C (no-surrounding client): "a " + BS + "a" -> "â",
            // "hoa " + BS + "s" -> "hóa", "a  " + BS + BS + "a" -> "â",
            // "hoa " + BS + BS + "o" -> "hô", "a " + BS + "b" -> "ab",
            // "a " + "a" -> "a a".
            (*electronGtkIc)->clearBuffer();
            (*electronGtkIc)->sendCharKey('a', true);
            (*electronGtkIc)->sendCharKey(' ', true);
            (*electronGtkIc)->sendSpecialKey(FcitxKey_BackSpace, 22, true);
            (*electronGtkIc)->sendCharKey('a', true);
            (*electronGtkIc)->sendCharKey(' ', true);
        });
        runner->add(100000, [electronGtkIc]() {
            FCITX_ASSERT((*electronGtkIc)->buffer() == "â ")
                << "No-surrounding a+space+BS+a got: ["
                << (*electronGtkIc)->buffer() << "]";
            (*electronGtkIc)->clearBuffer();
            for (char c : std::string("hoa ")) {
                (*electronGtkIc)->sendCharKey(c, true);
            }
            (*electronGtkIc)->sendSpecialKey(FcitxKey_BackSpace, 22, true);
            (*electronGtkIc)->sendCharKey('s', true);
            (*electronGtkIc)->sendCharKey(' ', true);
        });
        runner->add(100000, [electronGtkIc]() {
            FCITX_ASSERT((*electronGtkIc)->buffer() == "hóa ")
                << "No-surrounding hoa+space+BS+s got: ["
                << (*electronGtkIc)->buffer() << "]";
            (*electronGtkIc)->clearBuffer();
            (*electronGtkIc)->sendCharKey('a', true);
            (*electronGtkIc)->sendCharKey(' ', true);
            (*electronGtkIc)->sendCharKey(' ', true);
            (*electronGtkIc)->sendSpecialKey(FcitxKey_BackSpace, 22, true);
            (*electronGtkIc)->sendSpecialKey(FcitxKey_BackSpace, 22, true);
            (*electronGtkIc)->sendCharKey('a', true);
            (*electronGtkIc)->sendCharKey(' ', true);
        });
        runner->add(100000, [electronGtkIc]() {
            FCITX_ASSERT((*electronGtkIc)->buffer() == "â ")
                << "No-surrounding a+2spaces+2BS+a got: ["
                << (*electronGtkIc)->buffer() << "]";
            (*electronGtkIc)->clearBuffer();
            for (char c : std::string("hoa ")) {
                (*electronGtkIc)->sendCharKey(c, true);
            }
            (*electronGtkIc)->sendSpecialKey(FcitxKey_BackSpace, 22, true);
            (*electronGtkIc)->sendSpecialKey(FcitxKey_BackSpace, 22, true);
            (*electronGtkIc)->sendCharKey('o', true);
            (*electronGtkIc)->sendCharKey(' ', true);
        });
        runner->add(100000, [electronGtkIc]() {
            FCITX_ASSERT((*electronGtkIc)->buffer() == "hô ")
                << "No-surrounding hoa+space+2BS+o got: ["
                << (*electronGtkIc)->buffer() << "]";
            (*electronGtkIc)->clearBuffer();
            (*electronGtkIc)->sendCharKey('a', true);
            (*electronGtkIc)->sendCharKey(' ', true);
            (*electronGtkIc)->sendSpecialKey(FcitxKey_BackSpace, 22, true);
            (*electronGtkIc)->sendCharKey('b', true);
            (*electronGtkIc)->sendCharKey(' ', true);
            (*electronGtkIc)->sendCharKey('a', true);
            (*electronGtkIc)->sendCharKey(' ', true);
            (*electronGtkIc)->sendCharKey('a', true);
        });
        runner->add(100000, [electronGtkIc]() {
            FCITX_ASSERT((*electronGtkIc)->buffer() == "ab a a")
                << "No-surrounding ab / a a got: ["
                << (*electronGtkIc)->buffer() << "]";
            (*electronGtkIc)->focusOut();
            electronGtkIc->reset();
        });

        // 8B + 8C on Electron Ozone-Wayland (Mutter + lagged surrounding text).
        runner->add(5000, [instance, unikey, electronWlIc]() {
            RawConfig cfg;
            cfg.setValueByPath("InputMode", "Surrounding Text");
            cfg.setValueByPath("InputMethod", "Telex");
            cfg.setValueByPath("OutputCharset", "XUTF8");
            cfg.setValueByPath("SpellCheck", "True");
            cfg.setValueByPath("AutoNonVnRestore", "True");
            unikey->setConfig(cfg);

            SimulatedClientIC::Options opts;
            opts.frontendName = "ibus";
            opts.programName = "gnome-shell";
            opts.advertiseSurrounding = true;
            opts.sendSurroundingUpdates = true;
            opts.deferDone = true;
            opts.surroundingLagUsec = 3000;
            opts.forwardKeyDelayUsec = 0;
            *electronWlIc = std::make_unique<SimulatedClientIC>(instance, opts);
            (*electronWlIc)->focusIn();
            instance->setCurrentInputMethod(electronWlIc->get(), "unikey",
                                            false);
        });
        enqueueTypingWithBounce(electronWlIc, antigravityTelex, 8000);
        runner->add(120000, [electronWlIc, antigravityExpected]() {
            FCITX_ASSERT((*electronWlIc)->buffer() == antigravityExpected)
                << "Electron Wayland bounce got: [" << (*electronWlIc)->buffer()
                << "] expected: [" << antigravityExpected << "]";
            FCITX_ASSERT((*electronWlIc)->commitOverwrites() == 0);
            // 8C (Wayland SurroundingText): "a " + BS + "a" -> "â",
            // plus external caret click at end of "hoa" + "s" -> "hóa".
            (*electronWlIc)->clearBuffer();
            (*electronWlIc)->sendCharKey('a', true);
        });
        runner->add(15000, [electronWlIc]() {
            (*electronWlIc)->sendCharKey(' ', true);
        });
        runner->add(15000, [electronWlIc]() {
            (*electronWlIc)->sendSpecialKey(FcitxKey_BackSpace, 22, true);
        });
        runner->add(15000, [electronWlIc]() {
            (*electronWlIc)->sendCharKey('a', true);
        });
        runner->add(50000, [electronWlIc]() {
            FCITX_ASSERT((*electronWlIc)->buffer() == "â")
                << "Wayland a+space+BS+a got: [" << (*electronWlIc)->buffer()
                << "]";
            // Only the user's own BackSpace (1) was applied; "a" -> "â" used
            // atomic deleteSurroundingText with 0 injected BackSpaces.
            FCITX_ASSERT((*electronWlIc)->forwardedBackspaces() == 1)
                << "Expected only 1 user BackSpace, got: "
                << (*electronWlIc)->forwardedBackspaces();
            FCITX_ASSERT((*electronWlIc)->deleteSurroundingCount() > 0);
        });
        runner->add(230000, [electronWlIc]() {
            (*electronWlIc)->moveCaretExternally("hoa", 3);
            (*electronWlIc)->sendCharKey('s', true);
        });
        runner->add(50000, [electronWlIc]() {
            FCITX_ASSERT((*electronWlIc)->buffer() == "hóa")
                << "Wayland caret-at-end hoa+s got: ["
                << (*electronWlIc)->buffer() << "]";
            (*electronWlIc)->focusOut();
            electronWlIc->reset();
        });

        // 9. Coding CLI regression tests:
        //    9A. Lagged surrounding text (6ms) where the previous word's
        //        surrounding update arrives AFTER space is committed (must NOT
        //        glue the next word onto the previous word and produce "tất
        //        car", "chừa laij", "vaf", "conf", "laf").
        //    9B. xterm.js helper <textarea> clearing surroundingText to "" +
        //        Reset after every commit.
        const std::string codingCliTelex =
            "lamf taats car cacs phaanf maf khoong chuawf laij phaanf naof, "
            "hayx lamf ddaayf ddur ddeens khi hoanf taats taats car vaf "
            "khoong conf looix hieenr thij treen giao dieenj nuwax, nhows laf "
            "kieemr tra laij kix nhaats cos theer nhes. ";
        const std::string codingCliExpected =
            "làm tất cả các phần mà không chừa lại phần nào, hãy làm đầy đủ "
            "đến khi hoàn tất tất cả và không còn lỗi hiển thị trên giao diện "
            "nữa, nhớ là kiểm tra lại kĩ nhất có thể nhé. ";

        runner->add(5000, [instance, unikey, laggedIc]() {
            RawConfig cfg;
            cfg.setValueByPath("InputMode", "Surrounding Text");
            cfg.setValueByPath("InputMethod", "Telex");
            cfg.setValueByPath("OutputCharset", "XUTF8");
            cfg.setValueByPath("SpellCheck", "True");
            cfg.setValueByPath("AutoNonVnRestore", "True");
            unikey->setConfig(cfg);

            SimulatedClientIC::Options opts;
            opts.frontendName = "ibus";
            opts.programName = "gnome-shell";
            opts.advertiseSurrounding = true;
            opts.sendSurroundingUpdates = true;
            opts.deferDone = true;
            opts.surroundingLagUsec = 6000;
            opts.forwardKeyDelayUsec = 0;
            *laggedIc = std::make_unique<SimulatedClientIC>(instance, opts);
            (*laggedIc)->focusIn();
            instance->setCurrentInputMethod(laggedIc->get(), "unikey", false);
        });
        enqueueTyping(laggedIc, codingCliTelex, 5000, false);
        runner->add(120000, [laggedIc, codingCliExpected]() {
            FCITX_ASSERT((*laggedIc)->buffer() == codingCliExpected)
                << "Coding CLI lagged surrounding got: ["
                << (*laggedIc)->buffer() << "] expected: [" << codingCliExpected
                << "]";
            FCITX_ASSERT((*laggedIc)->commitOverwrites() == 0);
            (*laggedIc)->focusOut();
            laggedIc->reset();
        });

        runner->add(5000, [instance, unikey, xtermIc]() {
            RawConfig cfg;
            cfg.setValueByPath("InputMode", "Surrounding Text");
            cfg.setValueByPath("InputMethod", "Telex");
            cfg.setValueByPath("OutputCharset", "XUTF8");
            cfg.setValueByPath("SpellCheck", "True");
            cfg.setValueByPath("AutoNonVnRestore", "True");
            unikey->setConfig(cfg);

            SimulatedClientIC::Options opts;
            opts.frontendName = "ibus";
            opts.programName = "gnome-shell";
            opts.advertiseSurrounding = true;
            opts.sendSurroundingUpdates = true;
            opts.emptySurroundingHelper = true;
            opts.deferDone = false;
            opts.surroundingLagUsec = 0;
            opts.forwardKeyDelayUsec = 5000;
            *xtermIc = std::make_unique<SimulatedClientIC>(instance, opts);
            (*xtermIc)->focusIn();
            instance->setCurrentInputMethod(xtermIc->get(), "unikey", false);
        });
        enqueueTyping(xtermIc, "taats car vaf khoong conf laf laij ", 10000,
                      /*resetOnDiacritic=*/true);
        runner->add(120000, [xtermIc]() {
            FCITX_ASSERT((*xtermIc)->buffer() == "tất cả và không còn là lại ")
                << "xterm.js empty-textarea got: [" << (*xtermIc)->buffer()
                << "]";
            (*xtermIc)->focusOut();
            xtermIc->reset();
        });

        runner->start();
    });
}

void testInvalidConsonant(Instance *instance) {
    instance->eventDispatcher().schedule([instance]() {
        auto *unikey = instance->addonManager().addon("unikey", true);
        FCITX_ASSERT(unikey);
        auto *testfrontend = instance->addonManager().addon("testfrontend");
        auto uuid =
            testfrontend->call<ITestFrontend::createInputContext>("testapp");
        auto *ic = instance->inputContextManager().findByUUID(uuid);
        ic->focusIn();
        instance->setCurrentInputMethod(ic, "unikey", false);

        auto typeAndCommit = [&](std::initializer_list<const char *> keys,
                                 const std::string &expect) {
            testfrontend->call<ITestFrontend::pushCommitExpectation>(expect);
            for (const char *key : keys) {
                testfrontend->call<ITestFrontend::keyEvent>(uuid, Key(key),
                                                            false);
            }
            testfrontend->call<ITestFrontend::keyEvent>(uuid, Key("Return"),
                                                        false);
        };

        // Test with default config (Telex, SpellCheck=True,
        // AutoNonVnRestore=True, Macro=True).
        RawConfig config;
        config.setValueByPath("InputMode", "Pre-edit");
        config.setValueByPath("InputMethod", "Telex");
        config.setValueByPath("OutputCharset", "XUTF8");
        config.setValueByPath("SpellCheck", "True");
        config.setValueByPath("AutoNonVnRestore", "True");
        config.setValueByPath("Macro", "True");
        config.setValueByPath("ModifySurroundingText", "False");
        unikey->setConfig(config);

        // Lone "z" at word start followed by consonants (vnw_c with cs_nil).
        typeAndCommit({"z", "z"}, "zz");
        typeAndCommit({"z", "t"}, "zt");
        typeAndCommit({"z", "z", "a", "BackSpace", "z"}, "zzz");
        typeAndCommit({"z", "a", "BackSpace", "z"}, "zz");

        // Colloquial initial "z" words and valid "dz" cluster.
        typeAndCommit({"z", "o", "o"}, "zô");
        typeAndCommit({"z", "e", "e"}, "zê");
        typeAndCommit({"z", "a", "w", "c", "s"}, "zắc");
        typeAndCommit({"z", "a", "a", "y", "j"}, "zậy");
        typeAndCommit({"d", "z", "o", "o"}, "dzô");
        typeAndCommit({"d", "z", "o", "o", "s"}, "dzố");

        // "z" is never a valid ending consonant after vowel(s).
        typeAndCommit({"a", "z", "z"}, "azz");
        typeAndCommit({"b", "a", "z", "t"}, "bazt");
        typeAndCommit({"a", "z", "s"}, "azs");
        typeAndCommit({"b", "a", "z", "s"}, "bazs");
        typeAndCommit({"b", "a", "i", "z", "s"}, "baizs");
        typeAndCommit({"h", "u", "o", "w", "z"}, "huowz");

        // "dd" enables singleMode (processNoSpellCheck), followed by "zz".
        typeAndCommit({"d", "d", "z", "z"}, "đzz");

        // Telex tone removal with "z", then another "z".
        typeAndCommit({"b", "a", "s", "z"}, "ba");
        typeAndCommit({"b", "a", "s", "z", "z"}, "baz");

        // VNI: "z" after vowel must not shift tone position or accept tone.
        config.setValueByPath("InputMethod", "VNI");
        config.setValueByPath("AutoNonVnRestore", "False");
        unikey->setConfig(config);
        typeAndCommit({"h", "o", "a", "1", "z"}, "hóaz");
        typeAndCommit({"h", "u", "o", "7", "z"}, "huơz");
        typeAndCommit({"b", "a", "z", "1"}, "baz1");

        config.setValueByPath("InputMethod", "Telex");
        config.setValueByPath("AutoNonVnRestore", "True");
        // Macro=False exercises autoCommit putChar() -> engine_.pass() path.
        config.setValueByPath("Macro", "False");
        unikey->setConfig(config);
        testfrontend->call<ITestFrontend::pushCommitExpectation>(" ");
        for (const char *key : {"z", "z", "space"}) {
            testfrontend->call<ITestFrontend::keyEvent>(uuid, Key(key), false);
        }

        // SpellCheck=False exercises processNoSpellCheck() resetting "z" to
        // vnw_c.
        config.setValueByPath("Macro", "True");
        config.setValueByPath("SpellCheck", "False");
        config.setValueByPath("AutoNonVnRestore", "False");
        unikey->setConfig(config);
        typeAndCommit({"z", "z", "a", "BackSpace", "z"}, "zzz");
    });
}

} // namespace

int main() {
    setupTestingEnvironmentPath(TESTING_BINARY_DIR, {"bin"},
                                {TESTING_BINARY_DIR "/test"});
    // fcitx::Log::setLogRule("default=5,table=5,libime-table=5");
    char arg0[] = "testunikey";
    char arg1[] = "--disable=all";
    char arg2[] = "--enable=testim,testfrontend,unikey";
    char *argv[] = {arg0, arg1, arg2};
    fcitx::Log::setLogRule("default=5,unikey=5");
    Instance instance(FCITX_ARRAY_SIZE(argv), argv);
    instance.addonManager().registerDefaultLoader(nullptr);
    setup(&instance);
    std::shared_ptr<AsyncStepRunner> runner;
    testBasic(&instance);
    testType(&instance);
    testDirectCommit(&instance);
    testInvalidConsonant(&instance);
    testDirectCommitCorrectionDelay(&instance, runner);
    instance.exec();

    return 0;
}
