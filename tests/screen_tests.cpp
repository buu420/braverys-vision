#include "pane.h"
#include "reader.h"
#include "text.h"
#include "illustration.h"
#include "frame.h"
#include "cue_options.h"
#include <iostream>
#include <stdexcept>
using namespace a11y;
static void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
static NativePane picture(std::uintptr_t id,const char* path,std::uint64_t time=100) {
    NativePane p;p.pointer=id;p.owner=1000;p.root=2000;p.path=path;
    p.name=p.path.substr(p.path.find_last_of('/')+1);p.alpha=255;p.lastSeen=time;
    return p;
}
int main(){try {
    {
    auto backdrop=picture(18000,"Null_back/back_startsetting");
    backdrop.root=1999;backdrop.texture="back_startsetting";
    auto prompt=picture(18001,"Null_naiyou_all/TextBox_info");
    prompt.text=L"Choose the language for displayed text.";
    auto footer=picture(18002,"Null_caption_all/Null_caption_01/TextBox_01");
    footer.owner=1001;footer.text=L"D-pad up or down Select A Next";
    std::vector<NativePane> panes={backdrop,prompt,footer};
    const std::string choices="Null_naiyou_all/Null_choise_all/Null_koumoku_";
    const std::string confirmChoices="Null_naiyou_all/Null_confirm/Null_confirm_couror/Null_koumoku_";
    const int languages[]={10,11,12,13,14,15,20,16};
    for(int i=0;i<8;++i) {
        const auto slot="0"+std::to_string(i);
        auto row=picture(18010+i,(choices+slot+"/txt_setting_gengo_"+slot).c_str());
        row.texture="txt_setting_gengo_"+std::to_string(languages[i]);panes.push_back(row);
    }
    auto cursor=picture(18020,(choices+"01/Null_corsor_01/base_cursor_01").c_str());
    cursor.texture="base_cursor";panes.push_back(cursor);
    Reader setup;
    const auto entry=setup.Update(BuildScreen(panes));
    require(entry.find(prompt.text)!=std::wstring::npos&&entry.find(L"Selected English")!=std::wstring::npos&&
        entry.find(footer.text)!=std::wstring::npos,"First-run text language must read the prompt, current image label and native controls");
    require(setup.ReadScreen().find(L"Japanese. English. French. Italian. German. Spanish. Traditional Chinese. Korean")!=std::wstring::npos,
        "Read Screen must enumerate the rendered languages in on-screen order");
    panes.back().path=choices+"02/Null_corsor_02/base_cursor_02";panes.back().name="base_cursor_02";
    require(setup.Update(BuildScreen(panes))==L"French","Changing the text language must speak the highlighted choice");
    panes.back().owner=1100;
    require(setup.Update(BuildScreen(panes))==L"Selection unavailable"&&setup.Repeat()!=L"French",
        "A cursor from a different layout must not establish first-run focus");
    panes.resize(5);
    panes[1].text=L"Choose the language for voiced audio.";
    panes[2].text+=L" B Return";panes.push_back(cursor);
    const auto voiceEntry=setup.Update(BuildScreen(panes));
    require(voiceEntry.find(panes[1].text)!=std::wstring::npos&&voiceEntry.find(L"Selected English")!=std::wstring::npos&&
        voiceEntry.find(L"B Return")!=std::wstring::npos&&setup.ReadScreen().find(L"French")==std::wstring::npos,
        "Voice language must announce its new prompt, two current choices and Return control on the same reused layout");

    auto question=picture(18030,"Null_naiyou_all/Null_confirm/base_confirm_kakunin/TextBox_confirm_kakunin");
    question.text=L"Start the game with the above settings?";
    panes={backdrop,footer,question};
    const std::string settings="Null_naiyou_all/Null_confirm/Null_confirm_naiyou/";
    auto textLabel=picture(18031,(settings+"TextBox_confirm_gengo").c_str());textLabel.text=L"Text Language";
    auto textValue=picture(18032,(settings+"txt_confirm_gengo").c_str());textValue.texture="txt_setting_gengo_11";
    auto voiceLabel=picture(18033,(settings+"TextBox_confirm_voice").c_str());voiceLabel.text=L"Voiced Audio Language";
    auto voiceValue=picture(18034,(settings+"txt_confirm_voice").c_str());voiceValue.texture="txt_setting_gengo_10";
    auto yes=picture(18035,(confirmChoices+"08/TextBox_choise_08").c_str());yes.text=L"Yes";
    auto no=picture(18036,(confirmChoices+"09/TextBox_choise_09").c_str());no.text=L"No";
    auto confirmCursor=picture(18037,(confirmChoices+"09/Null_corsor_09/base_cursor_09").c_str());confirmCursor.texture="base_cursor";
    panes.insert(panes.end(),{textLabel,textValue,voiceLabel,voiceValue,yes,no,confirmCursor});
    const auto confirm=setup.Update(BuildScreen(panes));
    require(confirm.find(question.text)!=std::wstring::npos&&confirm.find(L"Text Language. English. Voiced Audio Language. Japanese. Yes. No")!=std::wstring::npos&&
        confirm.find(L"Selected No")!=std::wstring::npos,"The final setup check must pair each native label with its rendered value and read the selected action");
    panes.back().path=confirmChoices+"08/Null_corsor_08/base_cursor_08";panes.back().name="base_cursor_08";
    require(setup.Update(BuildScreen(panes))==L"Yes","The first-run confirmation cursor must announce Yes independently of the settings summary");
    panes[6].root=7777;
    setup.Update(BuildScreen(panes));
    require(setup.ReadScreen().find(L"Japanese")==std::wstring::npos,"A detached voice-language image must not be assigned to the confirmation");

    prompt.text=L"The icon below displays when the game is saving your data. Please do not quit the application while data is being saved.";
    footer.text=L"A Next";panes={backdrop,prompt,footer};
    require(setup.Update(BuildScreen(panes)).find(prompt.text)!=std::wstring::npos,"The first-run autosave notice must be read");
    panes.pop_back();
    require(setup.Update(BuildScreen(panes)).empty(),"The autosave notice must not repeat when its Next control goes away");
    auto saveBody=picture(18040,"all/Txt_only/TextBox_9line");
    saveBody.owner=1500;saveBody.textPane=true;saveBody.opaqueAncestors=true;saveBody.text=L"New user data created.";
    NativeDialogReceipt saveDialog;
    saveDialog.pointer=18041;saveDialog.owner=saveBody.owner;saveDialog.body=saveBody.pointer;
    saveDialog.epoch=1;saveDialog.state=1;saveDialog.kind=0;saveDialog.phase=0xD;saveDialog.timed=0;
    saveDialog.submitted=true;saveDialog.fresh=true;
    panes.push_back(saveBody);
    require(setup.Update(BuildScreen(panes,{},saveDialog))==L"Message. New user data created.",
        "The first-run save notice has a visible body before the normal dialog input-ready phase");
    const auto saveNotice=BuildScreen(panes,{},saveDialog);
    Reader transient;
    require(transient.Observe(saveNotice,100)==L"Message. New user data created.",
        "A fully identified, short-lived save notice must speak on the first visible observation");
    panes.back().alpha=0;
    require(BuildScreen(panes,{},saveDialog).items.empty(),"The timed save message must wait until the text is visible");
    panes.back().alpha=255;panes.erase(panes.begin());
    require(BuildScreen(panes,{},saveDialog).items.empty(),"Outside first run the normal common-dialog opening gate must still apply");
    }
    {
    auto header=picture(18101,"header/hdr_txt");header.texture="hdr_txt_summon_sele";
    auto ring=picture(18102,"Null_smn_square/Null_smn_square_01/Null_ring_a_loop/summon_ring_a");ring.texture="ring_first_a";
    auto instructions=picture(18103,"message_window/mes_win_a/fnt_mes");
    instructions.text=L"Select a summonstone and be granted your first summon.";
    auto footer=picture(18104,"Null_caption_all/Null_caption_01/TextBox_01");footer.text=L"A Confirm";
    auto stone=picture(18105,"Null_icon/Null_icon_01/Null_icon_smn_stone/none_stone_a");stone.texture="summon_lock_none";
    auto nextStone=stone;nextStone.pointer++;nextStone.owner++;
    auto preview=picture(18107,"Null_A13_summon/Null_info1/info_base/fnt_sumn_name_L");preview.texture="fnt_sumn_name_L_bah";
    Reader firstSummon;
    require(firstSummon.Update(BuildScreen({header,ring,instructions,footer,stone,nextStone,preview}))==
        L"Summon Selection. Select a summonstone and be granted your first summon. 2 summonstones. A Confirm",
        "First summonstone selection must announce the native instructions and count without exposing hidden identities");
    std::vector<NativePane> stoneRow={header,ring,instructions,footer};
    for(int i:{6,0,3,1,2,5,4}) {
        auto rendered=stone;
        rendered.pointer=18120+i;rendered.owner=1100+i;
        rendered.firstSummonStone=SummonStoneGeometry{static_cast<float>(i-3)*133.333f,i==0?1.0f:0.75f};
        stoneRow.push_back(rendered);
    }
    require(firstSummon.Update(BuildScreen(stoneRow)).find(L"Summonstone 1 of 7")!=std::wstring::npos,
        "The enlarged stone must be identified by its visible horizontal position");
    stoneRow[5].firstSummonStone->scale=0.75f;
    stoneRow[7].firstSummonStone->scale=1;
    require(firstSummon.Update(BuildScreen(stoneRow))==L"Summonstone 2 of 7",
        "Moving the visible highlight must announce the newly enlarged stone");
    stoneRow[5].firstSummonStone->scale=1;
    firstSummon.Update(BuildScreen(stoneRow));
    require(firstSummon.Repeat().find(L"Summonstone 2 of 7")==std::wstring::npos,
        "Two enlarged stones must not preserve a stale focus during animation");
    auto plate=picture(18108,"Null_A13_summon/Null_info1/info_base");plate.texture="plate_first";
    auto name=picture(18109,"Null_A13_summon/text_back/TextBox_info");name.text=L"Bahamut";
    auto description=picture(18110,"Null_A13_summon/Null_info2/TextBox_summon_info");description.text=L"Charge Speed: Slow";
    auto obtained=instructions;obtained.text=L"You obtained Bahamut's summonstone!";
    auto effect=picture(18111,"Null_A13_summon/Null_info2/kouka_head_base_01/fnt_head_before");effect.texture="fnt_head_before";
    auto effectText=picture(18112,"Null_A13_summon/Null_info2/kouka_base_b/TextBox_kouka1_a");effectText.text=L"Frenzied Bellow";
    require(firstSummon.Update(BuildScreen({plate,name,obtained,description,effect,effectText,footer}))==
        L"First summon. Bahamut. You obtained Bahamut's summonstone! Charge Speed: Slow. Pre-Summoning. Frenzied Bellow. A Confirm",
        "The separate first-summon reward must announce the rendered name, reward, effects and control");
    }
    {
    auto mode=picture(18200,"header/hdr_txt");mode.texture="hdr_txt_mode_sele";mode.owner=1200;
    auto category=picture(18201,"Null_window_all/window_base_00/TextBox_category");category.text=L"Player Name";
    auto title=picture(18202,"Null_window_all/TextBox_misson_title");title.text=L"Outline";
    auto body=picture(18203,"Null_window_all/TextBox_sentence_outgame");body.text=L"Player names appear in battle.";
    auto page=picture(18204,"Null_window_all/TextBox_slash/TextBox_elements");page.text=L"1";
    auto count=picture(18205,"Null_window_all/TextBox_slash/TextBox_denominator");count.text=L"3";
    auto caption=picture(18206,"Null_window_all/TextBox_caption");caption.text=L"B Return";
    std::vector<NativePane> intro={mode,category,title,body,page,count,caption};
    Reader guide;
    require(guide.Update(BuildScreen(intro))==L"Player Name. Outline. Page 1 of 3. Player names appear in battle. B Return. Next page",
        "The first-start Player Name guide must read its visible page without a System Tutorial controller");
    intro[2].text=L"How To";intro[3].text=L"Open Customize from mode selection.";intro[4].text=L"2";
    require(guide.Update(BuildScreen(intro))==L"Player Name. How To. Page 2 of 3. Open Customize from mode selection. B Return. Previous page. Next page",
        "Changing the Player Name guide must read the new page on the reused layout");
    intro[3].root++;
    require(BuildScreen(intro).items.empty(),"A foreign explanation must not be paired with the Player Name page count");
    intro[3].root--;intro.erase(intro.begin());
    require(BuildScreen(intro).help==L"Tutorial page unavailable","Other instruction windows must still require the normal controller receipt");
    }
    {
    auto unrelatedBody=picture(17000,"all/win_01/TextBox");unrelatedBody.text=L"Unsubmitted message";
    auto unrelatedFrame=picture(17001,"Null_window/black_window_base");
    require(!BuildScreen({unrelatedBody,unrelatedFrame}).modal,
        "Generic message paths without the current native dialog submission must not claim modal priority");
    }
    {
    // Combat's prerequisite character screen has a large image-name panel,
    // rather than the text-row chooser used by Sparring. Live PID105928 changed
    // Warrior of Light to Garland without any selection announcement.
    auto combatHeader=picture(11000,"header/hdr_txt");combatHeader.texture="hdr_txt_chr_sele";
    auto combatName=picture(11001,"chara_info/chr_inf_plt/txt_chr_name");combatName.owner=12000;combatName.texture="txt_chr_name_p_one100";
    auto combatType=picture(11002,"chara_info/chr_inf_plt/txt_typ");combatType.owner=12000;combatType.texture="txt_typ_01";
    auto combatLevel=picture(11003,"chara_info/chr_inf_plt/chr_lv_plt/fnt_chr_lv");combatLevel.owner=12000;combatLevel.text=L"1";
    auto combatRank=picture(11004,"chara_info/chr_inf_plt/chr_rnk_plt/class_00");combatRank.owner=12000;combatRank.texture="O_class_011";
    auto combatDetails=picture(11005,"chara_info/chr_inf_plt/fnt_chr_dtl");combatDetails.owner=12000;combatDetails.text=L"With powerful close-range attacks and solid defense.";
    std::vector<NativePane> combatSetup={combatHeader,combatName,combatType,combatLevel,combatRank,combatDetails};
    Reader combatSetupReader;
    require(combatSetupReader.Update(BuildScreen(combatSetup))==L"Character Selection. Warrior of Light. Type: Vanguard. Character level 1. Rank Silver E",
        "Combat character selection must announce its displayed image name and current information");
    combatSetup[1].texture="txt_chr_name_p_one200";combatSetup[5].text=L"Deranged Soul: Restrain Garland's target while V is held down.";
    require(combatSetupReader.Update(BuildScreen(combatSetup))==L"Garland. Type: Vanguard. Character level 1. Rank Silver E",
        "A changed displayed name at the same pane address must produce a selection announcement");
    require(combatSetupReader.ReadHelp().find(L"Deranged Soul")!=std::wstring::npos,
        "Character help must retain the displayed description and resolved control word");
    combatSetup[5].owner=13000;combatSetupReader.Update(BuildScreen(combatSetup));
    require(combatSetupReader.ReadScreen().find(L"Deranged Soul")==std::wstring::npos,
        "A different character panel cannot supply the selected panel's description");
    auto overlappingCharacter=combatSetup[1];overlappingCharacter.pointer=11006;overlappingCharacter.owner=13000;
    overlappingCharacter.texture="txt_chr_name_p_one100";overlappingCharacter.lastSeen=200;
    combatSetup.push_back(overlappingCharacter);combatSetupReader.Update(BuildScreen(combatSetup));
    require(combatSetupReader.Repeat()==L"Character selection unavailable",
        "Two opaque character body owners cannot establish which name belongs to the character header");
    require(combatSetupReader.ReadScreen().find(L"Warrior of Light")==std::wstring::npos&&
        combatSetupReader.ReadScreen().find(L"Garland")==std::wstring::npos,
        "A newer foreign character name must not win through recency when body ownership is ambiguous");
    combatSetup.pop_back();
    combatSetup[1].texture="unreviewed_character_image";combatSetupReader.Update(BuildScreen(combatSetup));
    require(combatSetupReader.Repeat().find(L"Character name unavailable")!=std::wstring::npos,
        "An unreviewed image must report unavailable rather than retain the prior character");
    combatSetup[0].alpha=0;
    require(BuildScreen(combatSetup).title!=L"Character Selection","A hidden character header must not identify another menu");
    // The next prerequisite is a four-row battle-set screen. Its cursor frame
    // remains visible while the hand animates; row labels are actual pictures.
    auto battleSetHeader=picture(11100,"header/hdr_txt");battleSetHeader.texture="hdr_txt_btlset_sele";
    const std::string battleSetRoot="Null_btlset/Null_list_all/Null_list_pos/";
    auto hpChoice=picture(11101,(battleSetRoot+"Null_choice/Null_choice_01/Null_choice_set_01/TextBox_choice_01").c_str());hpChoice.owner=14000;hpChoice.text=L"Shining Wave";
    auto exChoice=picture(11102,(battleSetRoot+"Null_choice/Null_choice_02/Null_choice_set_02/TextBox_choice_02").c_str());exChoice.owner=14000;exChoice.text=L"Set A";
    auto hpLabel=picture(11103,(battleSetRoot+"Null_title/Null_title_01/base_koumoku_01/fnt_btlset_koumoku_01").c_str());hpLabel.owner=14000;hpLabel.texture="fnt_btlset_hp";
    auto exLabel=picture(11104,(battleSetRoot+"Null_title/Null_title_02/base_koumoku_02/fnt_btlset_koumoku_02").c_str());exLabel.owner=14000;exLabel.texture="fnt_btlset_ex";
    auto setCursor=picture(11105,(battleSetRoot+"Null_choice/Null_choice_01/Null_csr_01/csr_choice_01").c_str());setCursor.owner=14000;setCursor.texture="cursor_choice";
    auto hpRegen=picture(11106,(battleSetRoot+"Null_choice/Null_conents_00/Null_skill_naiyou/TextBox_skill_00").c_str());hpRegen.owner=14000;hpRegen.text=L"HP Regen";
    auto poisonga=picture(11107,(battleSetRoot+"Null_choice/Null_conents_00/Null_skill_naiyou/TextBox_skill_01").c_str());poisonga.owner=14000;poisonga.text=L"Poisonga";
    auto hpExplanation=picture(11108,"Null_btlset/Null_info/Null_info_pos/Null_info_02/Null_info_naiyou_02/TextBox_info_sentence_02");hpExplanation.owner=14000;hpExplanation.text=L"Emit a pulse of light from afar.";
    std::vector<NativePane> battleSetPanes={battleSetHeader,hpChoice,exChoice,hpLabel,exLabel,setCursor,hpRegen,poisonga,hpExplanation};
    Reader battleSetReader;
    require(battleSetReader.Update(BuildScreen(battleSetPanes))==L"Battle Set Selection. HP Attack. Shining Wave",
        "Battle-set entry must announce the labeled focused value rather than an unlabeled dump");
    battleSetPanes[5].path=battleSetRoot+"Null_choice/Null_choice_02/Null_csr_02/csr_choice_02";
    require(battleSetReader.Update(BuildScreen(battleSetPanes))==L"EX Skills. Set A. HP Regen. Poisonga",
        "Changing the row must announce its label and the actual equipped skills even without the blinking hand");
    battleSetPanes[7].owner=15000;battleSetReader.Update(BuildScreen(battleSetPanes));
    require(battleSetReader.Repeat().find(L"Poisonga")==std::wstring::npos,"Foreign battle-set skill text must not enter the selected row");
    battleSetPanes[5].alpha=0;battleSetReader.Update(BuildScreen(battleSetPanes));
    require(battleSetReader.Repeat()==L"Battle set selection unavailable","Missing cursor evidence must report unavailable selection while retaining visible row values");
    require(battleSetReader.ReadScreen().find(L"HP Attack. Shining Wave")!=std::wstring::npos,"Cursor loss must preserve the displayed battle-set choices");
    }
    // Captured fields of the displayed two-stage System illustration. Cropped
    // UVs, fade/hidden hierarchy and changed shader parameters cannot describe an asset
    // as though the whole picture is still shown.
    TutorialImageGeometry imageGeometry;
    imageGeometry.propertiesVerified=true;imageGeometry.opaqueHierarchy=true;
    imageGeometry.stageCount=2;imageGeometry.width=1216;imageGeometry.height=688;
    imageGeometry.stages[0].uv={0,0,2,0,0,1,2,1};
    imageGeometry.stages[1].uv={0,0,1,0,0,1,1,1};
    for(auto& stage:imageGeometry.stages)stage.sx=stage.sy=1;
    imageGeometry.stages[0].shaderParameterA=0;imageGeometry.stages[0].shaderParameterB=0;
    imageGeometry.stages[1].shaderParameterA=2;imageGeometry.stages[1].shaderParameterB=1;
    for(auto& stage:imageGeometry.stages){stage.textureVerified=true;stage.samplerKey=0x15;}
    require(WholeTutorialImage(imageGeometry),"The live whole-image geometry must be accepted");
    // PID3124's complete Core pictures use this smaller native pane, with
    // unchanged full UVs, stage transforms, texture views and samplers.
    auto smallImage=imageGeometry;smallImage.width=405;smallImage.height=229;
    smallImage.stages[0].samplerKey=0x301416;smallImage.stages[1].samplerKey=0x301415;
    require(WholeTutorialImage(smallImage),"The complete Core picture at the live 405x229 pane size must retain its description");
    auto unprovedSize=smallImage;unprovedSize.height=688;
    require(!WholeTutorialImage(unprovedSize),"Mixed dimensions from different observed presentations cannot prove the full picture");
    unprovedSize=smallImage;unprovedSize.width=406;
    require(!WholeTutorialImage(unprovedSize),"An unobserved pane size must not inherit a whole-picture description");
    auto smallCrop=smallImage;smallCrop.stages[1].uv[2]=0.5f;
    require(!WholeTutorialImage(smallCrop),"A small pane with cropped UVs must still withhold the full picture");
    smallCrop=smallImage;smallCrop.samplerOverrideSeen=true;
    require(!WholeTutorialImage(smallCrop),"A small pane with an observed sampler override must still withhold the picture");
    auto cropped=imageGeometry;cropped.stages[1].uv[2]=0.5f;
    require(!WholeTutorialImage(cropped),"Cropped image coordinates cannot expose the full asset description");
    cropped=imageGeometry;cropped.stages[1].rotation=90;
    require(!WholeTutorialImage(cropped),"Changed stage transforms must withhold the image description");
    cropped=imageGeometry;cropped.stages[0].shaderParameterA=3;
    require(!WholeTutorialImage(cropped),"Changed shader parameters cannot assume the compared image still appears");
    cropped=imageGeometry;cropped.stageCount=1;
    require(!WholeTutorialImage(cropped),"A stage-1 asset must not be described if its stage is absent");
    cropped=imageGeometry;cropped.opaqueHierarchy=false;
    require(!WholeTutorialImage(cropped),"An unproved faded or hidden picture must withhold its description");
    cropped=imageGeometry;cropped.propertiesVerified=false;
    require(!WholeTutorialImage(cropped),"Failed native property reads must not masquerade as default image coordinates");
    cropped=imageGeometry;cropped.stages[0].samplerKey=0x17;
    require(!WholeTutorialImage(cropped),"BORDER U can mask the right half even when shader parameters and UVs are unchanged");
    cropped=imageGeometry;cropped.stages[0].samplerKey=0x1d;
    require(!WholeTutorialImage(cropped),"BORDER V cannot claim the whole mask remains opaque at its edges");
    cropped=imageGeometry;cropped.stages[1].samplerKey=0x17;
    require(!WholeTutorialImage(cropped),"The actual image sampler must also exclude an unproved border");
    cropped=imageGeometry;cropped.stages[1].samplerKey=UINT64_MAX;
    require(!WholeTutorialImage(cropped),"An all-ones texture sampler key must not inherit coverage from shader parameters");
    cropped=imageGeometry;cropped.stages[0].textureVerified=false;
    require(!WholeTutorialImage(cropped),"An unresolved or cropped texture object must withhold the full description");
    cropped=imageGeometry;cropped.samplerOverrideSeen=true;
    require(!WholeTutorialImage(cropped),"A retained device override must withhold descriptions even with unchanged texture-native keys");
    // Move Lists uses a separate native character grid, never the Combat or
    // System controllers. Its preview text may be outside the masked viewport.
    auto move0=picture(970,"Null_customize_menu/Null_menu_0000/Txt_menu_chr_0000");move0.text=L"Warrior of Light";
    auto move1=picture(971,"Null_customize_menu/Null_menu_0001/Txt_menu_chr_0001");move1.text=L"Garland";
    std::vector<NativePane> movePanes={move0,move1};
    for(auto& p:movePanes){p.tutorialOwner=1000;p.tutorialKind=2;p.tutorialState=3;p.tutorialRow=0;p.tutorialScroll=0;p.tutorialEnabled=1;}
    auto outsideMove=picture(972,"Null_comlist_all/Null_brave_all/TextBox_outline_0010");outsideMove.owner=8000;outsideMove.text=L"Unverified off-viewport move";movePanes.push_back(outsideMove);
    Reader moveReader;
    require(moveReader.Update(BuildScreen(movePanes))==L"Move Lists. 1. Warrior of Light","Move Lists must read its native character selection without a blinking hand");
    require(moveReader.ReadScreen().find(L"Unverified off-viewport")==std::wstring::npos,"Move Lists cannot expose unverified clipped preview text through the generic reader");
    auto expiredMove=movePanes;
    for(auto& p:expiredMove)if(p.tutorialOwner){p.tutorialState=-1;p.tutorialRow=-1;p.tutorialScroll=-1;}
    moveReader.Update(BuildScreen(expiredMove));
    require(moveReader.ReadScreen().find(L"Unverified off-viewport")==std::wstring::npos&&moveReader.ReadScreen().find(L"Character selection unavailable")!=std::wstring::npos,
        "Expired Move List state must preserve quarantine and explicitly report unavailable focus");
    for(auto& p:expiredMove){p.tutorialOwner=0;p.tutorialKind=0;}
    moveReader.Update(BuildScreen(expiredMove));
    require(moveReader.ReadScreen().find(L"Unverified off-viewport")==std::wstring::npos&&moveReader.ReadScreen().find(L"Move list text unavailable")!=std::wstring::npos,
        "Missing Move List receipts cannot expose the known scrolling content through generic text");
    auto moveHeader=picture(973,"header/hdr_txt");moveHeader.texture="hdr_txt_comlist";expiredMove.push_back(moveHeader);
    moveReader.Update(BuildScreen(expiredMove));
    require(moveReader.ReadScreen()==L"Move Lists. Character selection unavailable. Move list text unavailable",
        "The actual Move Lists header must report unavailable selection when all native receipts are missing");
    moveReader.Update(BuildScreen(movePanes));
    for(auto& p:movePanes)if(p.tutorialOwner)p.tutorialRow=1;
    require(moveReader.Update(BuildScreen(movePanes))==L"2. Garland","Moving the character grid must read the new native row");
    for(auto& p:movePanes)if(p.tutorialOwner){p.tutorialScroll=6;p.tutorialRow=0;}
    movePanes[0].text=L"Displayed scrolled character";movePanes[1].tutorialScroll=0;
    moveReader.Update(BuildScreen(movePanes));
    require(moveReader.ReadScreen().find(L"7. Displayed scrolled character")!=std::wstring::npos&&moveReader.ReadScreen().find(L"Garland")==std::wstring::npos,"Scrolled Move List rows must match the current native scroll receipt");
    for(auto& p:movePanes)if(p.tutorialOwner)p.tutorialState=2;
    require(BuildScreen(movePanes).items.empty(),"Move List opening transitions must withhold old character names and preview text");
    movePanes[0].tutorialState=3;movePanes[0].tutorialEnabled=0;
    moveReader.Update(BuildScreen(movePanes));
    require(moveReader.Repeat()==L"7. Displayed scrolled character. Greyed out","The public disabled flag must describe the displayed greying without inventing an unlock rule");
    movePanes[0].tutorialEnabled=-1;movePanes[0].tutorialScroll=-1;
    moveReader.Update(BuildScreen(movePanes));
    require(moveReader.Repeat()==L"Visible row 1. Displayed scrolled character. Availability unavailable","Unknown scroll and styling must remain explicitly unavailable");
    movePanes[0].tutorialState=5;movePanes[0].tutorialReturnCode=0x29;movePanes[0].tutorialReturnType=1;
    moveReader.Update(BuildScreen(movePanes));
    require(moveReader.ReadScreen().find(L"Move list text unavailable")!=std::wstring::npos&&moveReader.ReadHelp().find(L"Return: Escape")!=std::wstring::npos&&
        moveReader.ReadScreen().find(L"Unverified off-viewport")==std::wstring::npos,"Confirmed Move Lists must explicitly report unfinished content and current Return without leaking clipped text");
    // Shared displayed list paths have different native owners/controllers.
    // Combat's E/10 states must remain separate from System's state 3.
    auto topic0=picture(900,"Null_menu/Null_menu_anime_l/Null_menu_0000/TextBox_menu_0000");topic0.text=L"Story Mode Pt. 1";
    auto topic1=picture(901,"Null_menu/Null_menu_anime_l/Null_menu_0001/TextBox_menu_0001");topic1.text=L"???";
    auto topicHelp=picture(902,"Null_mog_info/TextBox_mog_info_1");topicHelp.text=L"???";
    std::vector<NativePane> tutorialPanes={topic0,topic1,topicHelp};
    for(auto& p:tutorialPanes){p.tutorialOwner=1000;p.tutorialState=0xE;p.tutorialRow=1;}
    Reader tutorialReader;
    require(tutorialReader.Update(BuildScreen(tutorialPanes))==L"Tutorial. 2. Question marks","Tutorial must announce native selection even when no hand is drawn");
    // Combat keeps the battle HUD drawn underneath its category/lesson menu.
    // PID73972 spoke Battle and ignored category navigation despite a stateE
    // receipt linking the visible Basics/Advanced/Core Battles rows.
    auto tutorialOverlay=tutorialPanes;
    tutorialOverlay[0].text=L"Basics";tutorialOverlay[1].text=L"Advanced";
    for(auto& p:tutorialOverlay)p.tutorialRow=0;
    auto tutorialOverlayHeader=picture(905,"header/hdr_txt");tutorialOverlayHeader.texture="hdr_txt_tutorial";
    tutorialOverlay.push_back(tutorialOverlayHeader);
    auto underlyingHp=picture(906,"Null_ALL/my_base_02/Null_num_hp/num_hp_4");underlyingHp.owner=9000;
    underlyingHp.texture="num_hp_b";underlyingHp.valueSourceTexture=underlyingHp.texture;underlyingHp.displayedValue=0;
    tutorialOverlay.push_back(underlyingHp);
    Reader overlayReader;
    require(overlayReader.Update(BuildScreen(tutorialOverlay))==L"Tutorial. 1. Basics",
        "An active Combat category menu must take speech priority over the background battle HUD");
    tutorialOverlay[0].text=L"Movement";tutorialOverlay[1].text=L"Targeting";
    for(auto& p:tutorialOverlay)if(p.tutorialOwner){p.tutorialState=0x10;p.tutorialCategory=0;p.tutorialRow=1;}
    require(overlayReader.Update(BuildScreen(tutorialOverlay))==L"2. Targeting"&&
        overlayReader.ReadScreen().find(L"HP ")==std::wstring::npos,
        "The active lesson list must retain native focus without leaking background HUD values");
    for(auto& p:tutorialOverlay)if(p.tutorialOwner)p.tutorialState=0xF;
    require(BuildScreen(tutorialOverlay).items.empty(),"An animating Tutorial list must not fall through to unrelated battle announcements");
    for(auto& p:tutorialOverlay)if(p.tutorialOwner||p.texture=="hdr_txt_tutorial")p.alpha=0;
    require(BuildScreen(tutorialOverlay).title==L"Battle","When the Tutorial menu is hidden the normal battle overview must remain available");
    auto topic2=picture(904,"Null_menu/Null_menu_anime_l/Null_menu_0002/TextBox_menu_0002");topic2.text=L"???";
    topic2.tutorialOwner=1000;topic2.tutorialState=0xE;topic2.tutorialRow=1;tutorialPanes.push_back(topic2);
    tutorialReader.Update(BuildScreen(tutorialPanes));
    require(tutorialReader.ReadScreen().find(L"2. Question marks. 3. Question marks")!=std::wstring::npos,"Full-screen reading must retain every displayed unknown row in its own position");
    tutorialPanes.pop_back();
    tutorialPanes[0].tutorialRow=0;tutorialPanes[1].tutorialRow=0;tutorialPanes[2].tutorialRow=0;
    tutorialPanes[2].text=L"Learn about story mode and obtaining memoria.";
    require(tutorialReader.Update(BuildScreen(tutorialPanes))==L"1. Story Mode Pt. 1","Moving to a named topic must read only that selection");
    require(tutorialReader.ReadHelp()==L"Learn about story mode and obtaining memoria.","Tutorial help must follow the active native list");
    auto foreignTopic=topic0;foreignTopic.owner=9000;foreignTopic.lastSeen=110;foreignTopic.text=L"Other layout";tutorialPanes.push_back(foreignTopic);
    tutorialReader.Update(BuildScreen(tutorialPanes));
    require(tutorialReader.ReadScreen().find(L"Other layout")==std::wstring::npos,"Another Tutorial layout cannot replace active row text");
    tutorialPanes.pop_back();
    for(auto& p:tutorialPanes){p.tutorialState=0x10;p.tutorialCategory=0;p.tutorialRow=1;}
    tutorialPanes[0].text=L"Lesson A";tutorialPanes[1].text=L"Lesson B";
    auto lessonHelp=picture(903,"Null_mog_info/TextBox_mog_info_2");lessonHelp.text=L"Displayed lesson explanation.";
    lessonHelp.tutorialOwner=1000;lessonHelp.tutorialState=0x10;lessonHelp.tutorialCategory=0;lessonHelp.tutorialRow=1;tutorialPanes.push_back(lessonHelp);
    tutorialReader.Update(BuildScreen(tutorialPanes));
    require(tutorialReader.Repeat()==L"2. Lesson B"&&tutorialReader.ReadHelp()==L"Displayed lesson explanation.","Lesson focus and help must use the child controller, not its parent category");
    auto lessonBadge=picture(907,"Null_menu/Null_menu_anime_l/Null_menu_0001/Null_clear_0001/TextBox_clear_0001");
    lessonBadge.texture="txt_cleared";lessonBadge.tutorialOwner=1000;lessonBadge.tutorialState=0x10;
    lessonBadge.tutorialCategory=0;lessonBadge.tutorialRow=1;lessonBadge.tutorialClearedRow=1;
    tutorialPanes.push_back(lessonBadge);tutorialReader.Update(BuildScreen(tutorialPanes));
    require(tutorialReader.Repeat()==L"2. Lesson B. Cleared",
        "The actually drawn CLEARED lesson badge must be spoken with its current visible row");
    tutorialPanes.back().tutorialCategory=1;tutorialReader.Update(BuildScreen(tutorialPanes));
    require(tutorialReader.Repeat()==L"2. Lesson B. Completion status unavailable",
        "A reused badge from a different Combat category cannot mark the current row cleared");
    tutorialPanes.back().tutorialCategory=0;tutorialPanes.back().tutorialClearedRow=-1;
    tutorialReader.Update(BuildScreen(tutorialPanes));
    require(tutorialReader.Repeat()==L"2. Lesson B. Completion status unavailable",
        "An expired badge receipt must report missing completion information");
    tutorialPanes.back().tutorialClearedRow=1;tutorialPanes.back().texture="unreviewed_badge";
    tutorialReader.Update(BuildScreen(tutorialPanes));
    require(tutorialReader.Repeat()==L"2. Lesson B. Completion status unavailable",
        "An unknown badge texture cannot be named Cleared");
    tutorialPanes.back()=lessonBadge;tutorialPanes.back().alpha=153;
    tutorialReader.Update(BuildScreen(tutorialPanes));
    require(tutorialReader.Repeat()==L"2. Lesson B",
        "A partially faded lesson badge cannot inherit completed-objective text's alpha exception");
    tutorialPanes.back()=lessonBadge;tutorialPanes.back().owner=9000;
    tutorialReader.Update(BuildScreen(tutorialPanes));
    require(tutorialReader.Repeat()==L"2. Lesson B","A foreign layout's badge cannot mark this lesson cleared");
    tutorialPanes.back()=lessonBadge;auto duplicateBadge=lessonBadge;duplicateBadge.pointer=908;
    tutorialPanes.push_back(duplicateBadge);tutorialReader.Update(BuildScreen(tutorialPanes));
    require(tutorialReader.Repeat()==L"2. Lesson B. Completion status unavailable",
        "Ambiguous completion badges must not silently claim a cleared row");
    tutorialPanes.pop_back();tutorialPanes.pop_back();
    auto emptyLesson=topic0;emptyLesson.tutorialState=0x10;emptyLesson.tutorialOwner=1000;
    emptyLesson.tutorialRow=0;emptyLesson.tutorialCategory=0;
    require(BuildScreen({emptyLesson,lessonBadge}).items.front().text.find(L"Cleared")==std::wstring::npos,
        "A badge for another visible row cannot be attached to a missing lesson label");
    // The fourth address at 4F8 + category*F0 is the pause menu, not a lesson
    // menu. A malformed receipt must not attach its row to stale lesson text.
    for(auto& p:tutorialPanes)p.tutorialCategory=3;
    require(BuildScreen(tutorialPanes).items.empty(),"An out-of-range Combat category must not turn pause-menu focus into a spoken lesson selection");
    for(auto& p:tutorialPanes)p.tutorialCategory=0;
    tutorialPanes[1].text=L" ";tutorialReader.Update(BuildScreen(tutorialPanes));
    require(tutorialReader.Repeat()==L"2. Topic title unavailable","A blank selected Tutorial title must explicitly report missing information");
    for(auto& p:tutorialPanes)p.tutorialState=0xF;
    require(BuildScreen(tutorialPanes).items.empty(),"Tutorial list transitions must not pair previous labels with the new controller");
    auto unrelatedList=topic0;unrelatedList.tutorialOwner=0;unrelatedList.tutorialState=-1;
    require(BuildScreen({unrelatedList}).title!=L"Tutorial","A reused list path without Tutorial ownership or header cannot name another screen Tutorial");
    std::vector<NativePane> systemPanes={topic0,topic1,topicHelp};
    for(auto& p:systemPanes){p.tutorialKind=1;p.tutorialState=3;p.tutorialOwner=1000;p.tutorialRow=0;p.tutorialScroll=0;}
    systemPanes[2].text=L"Learn about story mode and obtaining memoria.";
    Reader systemReader;
    require(systemReader.Update(BuildScreen(systemPanes))==L"Tutorial. 1. Story Mode Pt. 1","System's separate state3 controller must produce its actual selection");
    for(auto& p:systemPanes){p.tutorialRow=1;p.tutorialScroll=6;}
    systemPanes[0].text=L"Displayed new topic";systemPanes[1].text=L"???";systemPanes[2].text=L"???";
    require(systemReader.Update(BuildScreen(systemPanes))==L"8. Question marks","System scrolling must pair the visible row with its absolute list position");
    require(systemReader.ReadScreen().find(L"7. Displayed new topic. 8. Question marks")!=std::wstring::npos,"Recycled System slots must read their newly displayed titles and positions");
    for(auto& p:systemPanes)p.tutorialRow=-1;
    systemReader.Update(BuildScreen(systemPanes));
    require(systemReader.Repeat()==L"Tutorial selection unavailable"&&systemReader.ReadScreen().find(L"7. Displayed new topic. 8. Question marks")!=std::wstring::npos,"Unavailable focus must preserve a known System scroll position");
    for(auto& p:systemPanes)p.tutorialScroll=-1;
    systemReader.Update(BuildScreen(systemPanes));
    require(systemReader.ReadScreen().find(L"Visible row 1. Displayed new topic. Visible row 2. Question marks")!=std::wstring::npos,"Unknown System scroll must use visible slots instead of claiming an absolute position");
    for(auto& p:systemPanes)p.tutorialState=4;
    require(BuildScreen(systemPanes).items.empty(),"System's transition to an instruction screen must not retain list focus");
    // Actual C03_Tutorial_00 paths captured on Player Name pages 1 and 2.
    auto slideCategory=picture(910,"Null_window_all/window_base_00/TextBox_category");slideCategory.text=L"Player Name";
    auto slideTitle=picture(911,"Null_window_all/TextBox_misson_title");slideTitle.text=L"Outline";
    auto slideBody=picture(912,"Null_window_all/TextBox_sentence_outgame");slideBody.text=L"Displayed explanation.";
    auto slideNumber=picture(913,"Null_window_all/TextBox_slash/TextBox_elements");slideNumber.text=L"1";
    auto slideCount=picture(914,"Null_window_all/TextBox_slash/TextBox_denominator");slideCount.text=L"3";
    auto slideCaption=picture(915,"Null_window_all/TextBox_caption");slideCaption.text=L"Right mouse button Return";
    std::vector<NativePane> slides={slideCategory,slideTitle,slideBody,slideNumber,slideCount,slideCaption};
    for(auto& p:slides){p.tutorialOwner=2000;p.tutorialKind=1;p.tutorialState=5;p.tutorialWindowOwner=1000;p.tutorialWindowState=2;p.tutorialPage=0;p.tutorialPageCount=3;p.tutorialWindowEpoch=1;p.tutorialReturnCode=0x29;p.tutorialReturnType=1;p.tutorialReturnVariant=0;}
    auto underlay=topic0;underlay.owner=2000;underlay.tutorialOwner=2000;underlay.tutorialKind=1;underlay.tutorialState=3;underlay.tutorialRow=0;
    auto backgroundGuide=picture(916,"Null_caption_all/Null_caption_00/TextBox_00");backgroundGuide.owner=3000;backgroundGuide.text=L"Background Confirm";
    slides.push_back(underlay);slides.push_back(backgroundGuide);
    auto slideScreen=BuildScreen(slides);
    require(slideScreen.modal&&slideScreen.id&&slideScreen.title==L"Tutorial","The instruction window must take priority over the underlying Tutorial list");
    Reader slideReader;
    auto slideSpeech=slideReader.Update(slideScreen);
    require(slideSpeech==L"Tutorial. Player Name. Outline. Page 1 of 3. Displayed explanation. Right mouse button Return. Keyboard or mouse Return: Escape. Next page","Instruction entry must read the displayed title, page, explanation and its own controls in order");
    require(slideReader.ReadHelp()==L"Displayed explanation. Right mouse button Return. Keyboard or mouse Return: Escape. Next page","Instruction help must exclude background Confirm/Return prompts");
    require(slideReader.ReadHelp().find(L"Keyboard or mouse Return: Escape")!=std::wstring::npos,"Instruction guidance must name the current native Cancel binding even when the displayed mouse caption differs");
    for(auto& p:slides)if(p.tutorialWindowOwner){p.tutorialReturnCode=-1;p.tutorialReturnType=-1;p.tutorialReturnVariant=-1;}
    slideReader.Update(BuildScreen(slides));
    require(slideReader.ReadHelp().find(L"Return binding unavailable")!=std::wstring::npos&&slideReader.ReadHelp().find(L"Escape")==std::wstring::npos,"An unread native Cancel binding must not inherit a default Escape label");
    for(auto& p:slides)if(p.tutorialWindowOwner){p.tutorialReturnCode=0x29;p.tutorialReturnType=1;p.tutorialReturnVariant=0;}
    for(auto& p:slides)if(p.tutorialWindowOwner)p.tutorialPage=1;
    slides[1].text=L"How To";slides[2].text=L"The next displayed explanation.";slides[3].text=L"2";
    slideSpeech=slideReader.Update(BuildScreen(slides));
    require(slideSpeech==L"Tutorial. Player Name. How To. Page 2 of 3. The next displayed explanation. Right mouse button Return. Keyboard or mouse Return: Escape. Previous page. Next page","Changing instruction pages must automatically announce the new page");
    auto foreignSlide=slides[2];foreignSlide.owner=9000;foreignSlide.lastSeen=110;foreignSlide.text=L"Foreign explanation";slides.push_back(foreignSlide);
    require(slideReader.Update(BuildScreen(slides)).empty()&&slideReader.ReadScreen().find(L"Foreign")==std::wstring::npos,"An unlinked instruction layout must not replace the current page text");
    slides.pop_back();
    const auto currentSlideBody=slides[2];
    slides[2].tutorialPage=0;slides[2].lastSeen=90;slides[2].text=L"Stale same-owner explanation.";
    slideReader.Update(BuildScreen(slides));
    require(slideReader.ReadScreen().find(L"Explanation unavailable")!=std::wstring::npos&&slideReader.ReadScreen().find(L"Stale same-owner")==std::wstring::npos,"A same-owner body from a different page must not be paired with the new counter");
    slides[2]=currentSlideBody;slides[2].tutorialWindowOwner=0;slides[2].lastSeen=90;
    slideReader.Update(BuildScreen(slides));
    require(slideReader.ReadScreen().find(L"Explanation unavailable")!=std::wstring::npos,"An unlinked same-owner body must not supply an instruction page");
    slides[2]=currentSlideBody;
    for(auto& p:slides)if(p.tutorialWindowOwner)p.tutorialWindowEpoch=2;
    slides[2].tutorialWindowEpoch=1;slides[2].lastSeen=90;slides[2].text=L"Previous topic explanation.";
    slideReader.Update(BuildScreen(slides));
    require(slideReader.ReadScreen().find(L"Explanation unavailable")!=std::wstring::npos&&slideReader.ReadScreen().find(L"Previous topic")==std::wstring::npos,"Reopening the reused layout must reject the previous topic even when its page and count match");
    slides[2]=currentSlideBody;slides[2].tutorialWindowEpoch=2;
    slides[5].text=L"^00~DRAW_TEXTURE,TEXTURE_999~ Return";
    slideReader.Update(BuildScreen(slides));
    require(slideReader.ReadHelp().find(L"Navigation instructions unavailable")!=std::wstring::npos&&slideReader.ReadScreen().find(L"999")==std::wstring::npos,"An unresolved instruction control glyph must be explicitly unavailable rather than a texture label");
    slides[5].text=L"Right mouse button Return";
    slides[0].tutorialPage=0;slides[0].lastSeen=90;
    slideReader.Update(BuildScreen(slides));
    require(slideReader.ReadScreen().find(L"Topic title unavailable. How To")!=std::wstring::npos,"A missing category receipt must preserve a valid displayed page title and state the missing topic");
    slides[0].tutorialPage=1;slides[0].lastSeen=100;
    slides[2].text=L"";slideReader.Update(BuildScreen(slides));
    require(slideReader.ReadScreen().find(L"Explanation unavailable")!=std::wstring::npos,"Missing tutorial explanation must be stated explicitly");
    slides[2].text=L"The next displayed explanation.";slides[3].text=L"1";
    slideReader.Update(BuildScreen(slides));
    require(slideReader.ReadScreen().find(L"Tutorial page unavailable")!=std::wstring::npos&&slideReader.ReadScreen().find(L"The next displayed")==std::wstring::npos,"A rendered/native page mismatch must not associate old text with a new page");
    slides[3].text=L"2";
    auto illustration=slides[5];illustration.pointer=1991;illustration.path="Null_window_all/temporary_image";
    illustration.name="temporary_image";illustration.text.clear();illustration.texture="img_mask";slides.push_back(illustration);
    slideReader.Update(BuildScreen(slides));
    require(slideReader.ReadScreen().find(L"Illustration description unavailable")!=std::wstring::npos,"A displayed tutorial illustration with no verified description must not be silently omitted");
    slides.back().tutorialIllustrationTexture="img_outgame_CS_STEAM_00_00";
    slideReader.Update(BuildScreen(slides));
    require(slideReader.ReadScreen().find(L"Before the Dawn")!=std::wstring::npos,"A currently bound verified picture must contribute its visible cutscene text");
    slides.back().tutorialIllustrationTexture="img_outgame_CS_STEAM_00_01";
    const auto changedIllustration=slideReader.Update(BuildScreen(slides));
    require(changedIllustration.find(L"enlarged")!=std::wstring::npos,"Changing the bound picture must replace its description automatically");
    const auto described=slideReader.ReadScreen();
    require(described.find(L"enlarged")<described.find(L"Right mouse button Return"),"The image description must precede the current page's navigation prompts");
    FrameStore illustrationFrames;illustrationFrames.Begin();
    for(const auto& pane:slides)illustrationFrames.Record(pane);
    illustrationFrames.Complete(110);
    auto cachedIllustration=illustrationFrames.Snapshot(111);
    WithholdTutorialIllustrations(cachedIllustration,false);
    Reader cachedImageReader;cachedImageReader.Update(BuildScreen(cachedIllustration));
    require(cachedImageReader.ReadScreen().find(L"enlarged")!=std::wstring::npos,"An untouched sampler must preserve a verified cached illustration");
    WithholdTutorialIllustrations(cachedIllustration,true);
    cachedImageReader.Observe(BuildScreen(cachedIllustration),112);
    require(cachedImageReader.Repeat().find(L"Illustration description unavailable")!=std::wstring::npos&&
        cachedImageReader.ReadScreen().find(L"enlarged")==std::wstring::npos&&
        cachedImageReader.ReadHelp().find(L"enlarged")==std::wstring::npos,
        "A later sampler override must revoke a completed frame's image description without waiting for another picture draw");
    require(cachedImageReader.ReadScreen().find(L"The next displayed explanation")!=std::wstring::npos,
        "Withdrawing an illustration must preserve the displayed instruction text");
    slides.back().tutorialPage=0;
    slideReader.Update(BuildScreen(slides));
    require(slideReader.ReadScreen().find(L"Illustration")==std::wstring::npos,"A previous page's illustration receipt cannot add content to the current page");
    slides.back().tutorialPage=1;slides.back().tutorialWindowEpoch=1;
    slideReader.Update(BuildScreen(slides));
    require(slideReader.ReadScreen().find(L"enlarged")==std::wstring::npos,"A previous opening's image cannot leak its description into the reused window");
    slides.back().tutorialWindowEpoch=2;slides.back().tutorialIllustrationTexture="img_outgame_unverified";
    slideReader.Update(BuildScreen(slides));
    require(slideReader.ReadScreen().find(L"Illustration description unavailable")!=std::wstring::npos,"An unknown replacement image must explicitly replace the previous description");
    slides.pop_back();
    for(auto& p:slides)if(p.tutorialWindowOwner)p.tutorialWindowState=3;
    require(BuildScreen(slides).items.empty(),"A closing instruction window must not announce stale page contents or the underlying list");
    // Combat's first live Movement and Camera page uses a different body pane
    // from System, and overlays the battle HUD instead of the topic list.
    auto combatTopic=picture(2010,"Null_window_all/window_base_00/TextBox_category");combatTopic.text=L"Movement and Camera";
    auto combatPageTitle=picture(2011,"Null_window_all/TextBox_misson_title");combatPageTitle.text=L"Character Movement";
    auto combatSentence=picture(2012,"Null_window_all/TextBox_sentence");
    combatSentence.text=L"We'll start with the most fundamental skill: movement. Push Left stick in the direction you wish to move your character.";
    auto combatNumber=picture(2013,"Null_window_all/TextBox_slash/TextBox_elements");combatNumber.text=L"1";
    auto combatCount=picture(2014,"Null_window_all/TextBox_slash/TextBox_denominator");combatCount.text=L"5";
    auto combatCaption=picture(2015,"Null_window_all/TextBox_caption");combatCaption.text=L"A Return Y Begin Tutorial";
    auto combatImage=picture(2016,"Null_window_all/temporary_image");combatImage.tutorialIllustrationTexture="img_outgame_CS_STEAM_00_01";
    std::vector<NativePane> combatSlide={combatTopic,combatPageTitle,combatSentence,combatNumber,combatCount,combatCaption,combatImage};
    for(auto& p:combatSlide){p.tutorialOwner=2000;p.tutorialKind=0;p.tutorialState=6;p.tutorialWindowOwner=1000;p.tutorialWindowState=2;p.tutorialPage=0;p.tutorialPageCount=5;p.tutorialWindowEpoch=7;p.tutorialPageReady=true;p.tutorialReturnCode=0x29;p.tutorialReturnType=1;p.tutorialReturnVariant=0;}
    auto combatHud=picture(2017,"Null_ALL/my_base_02/Null_num_hp/num_hp_4");combatHud.texture="num_hp_b";combatHud.owner=3000;combatHud.displayedValue=3;
    require(BuildScreen({combatHud}).title==L"Battle","The instruction underlay fixture must actually identify the native battle HUD");
    combatSlide.push_back(combatHud);
    auto lostCombatReceipt=combatSlide;
    for(auto& p:lostCombatReceipt){p.tutorialOwner=0;p.tutorialWindowOwner=0;p.tutorialState=-1;p.tutorialWindowState=-1;p.tutorialWindowEpoch=0;p.tutorialPageReady=false;}
    Reader lostCombatReader;const auto lostCombatScreen=BuildScreen(lostCombatReceipt);
    lostCombatReader.Update(lostCombatScreen);
    require(lostCombatScreen.modal&&lostCombatReader.ReadScreen()==L"Tutorial. Tutorial page unavailable",
        "Complete instruction receipt loss must quarantine the visible C03 window rather than expose its stale text or background HUD");
    Reader combatSlideReader;auto combatSlideScreen=BuildScreen(combatSlide);
    require(combatSlideScreen.modal&&combatSlideScreen.id&&combatSlideScreen.title==L"Tutorial","The current Combat instruction window must take priority over the battle HUD");
    auto combatSlideSpeech=combatSlideReader.Update(combatSlideScreen);
    require(combatSlideSpeech.find(L"Movement and Camera. Character Movement. Page 1 of 5")!=std::wstring::npos&&
        combatSlideSpeech.find(L"Push Left stick")!=std::wstring::npos&&combatSlideSpeech.find(L"A Return Y Begin Tutorial")!=std::wstring::npos,
        "Combat instruction entry must read both displayed titles, the current page, sentence and controls");
    require(combatSlideSpeech.find(L"enlarged")==std::wstring::npos&&combatSlideSpeech.find(L"Illustration description unavailable")!=std::wstring::npos,
        "An in-game illustration must never inherit a reviewed System image description");
    {
    // Actual Core pages bind 18_01, 18_03, 18_03, 18_04. These fixtures catch
    // a missing Combat branch, an image-only change being dropped, stale
    // page/opening ownership, and revocation failing to reach reader commands.
    auto coreSlide=combatSlide;
    coreSlide[0].text=L"Attacking the Enemy Core";
    coreSlide[1].text=L"Attacking the Enemy Core";
    coreSlide[2].text=L"Destroying the enemy party's core is key to victory, and very similar to destroying normal summoning cores.";
    coreSlide[4].text=L"4";
    for(auto& p:coreSlide)if(p.tutorialWindowOwner)p.tutorialPageCount=4;
    coreSlide[6].tutorialIllustrationTexture="img_ingame_cs_STEAM_18_01";
    Reader coreReader;const auto coreEntry=coreReader.Update(BuildScreen(coreSlide));
    require(coreEntry.find(L"red crystal")!=std::wstring::npos,
        "Core entry must read its currently bound public red-crystal illustration");
    require(coreEntry.find(L"red crystal")<coreEntry.find(L"A Return")&&coreEntry.find(L"Battle.")==std::wstring::npos,
        "The current Core picture must precede controls and retain priority over the HUD");
    require(coreReader.Repeat().find(L"red crystal")!=std::wstring::npos&&
        coreReader.ReadScreen().find(L"red crystal")!=std::wstring::npos&&coreReader.ReadHelp().find(L"red crystal")!=std::wstring::npos,
        "All reader commands must retain the current Core illustration");
    for(auto& p:coreSlide)if(p.tutorialWindowOwner)p.tutorialPage=1;
    coreSlide[1].text=L"How to Attack";coreSlide[3].text=L"2";
    coreSlide[2].text=L"The difference, however, is the core will be immune from damage if even one member of the enemy party is near.";
    coreSlide[6].tutorialIllustrationTexture="img_ingame_cs_STEAM_18_03";
    const auto coreSecond=coreReader.Update(BuildScreen(coreSlide));
    require(coreSecond.find(L"barrier")!=std::wstring::npos&&coreSecond.find(L"second figure")!=std::wstring::npos,
        "Changing the actual Core picture must replace the description with the visible barrier and second figure");
    for(auto& p:coreSlide)if(p.tutorialWindowOwner)p.tutorialPage=2;
    coreSlide[3].text=L"3";coreSlide[2].text=L"You should first expel any enemies from the area before attacking.";
    coreReader.Update(BuildScreen(coreSlide));
    require(coreReader.ReadScreen().find(L"Page 3 of 4")!=std::wstring::npos&&coreReader.ReadHelp().find(L"barrier")!=std::wstring::npos,
        "A repeated picture on a new Core page must remain available with the new native sentence");
    for(auto& p:coreSlide)if(p.tutorialWindowOwner)p.tutorialPage=3;
    coreSlide[1].text=L"Practice";coreSlide[3].text=L"4";
    coreSlide[2].text=L"Now, try it for yourself—force the enemy out of their area and then smash their core to pieces!";
    coreSlide[6].tutorialIllustrationTexture="img_ingame_cs_STEAM_18_04";
    const auto coreLast=coreReader.Update(BuildScreen(coreSlide));
    require(coreLast.find(L"red crystal")!=std::wstring::npos&&coreLast.find(L"barrier")==std::wstring::npos&&
        coreReader.ReadScreen().find(L"Next page")==std::wstring::npos,
        "The last Core page must replace the barrier picture and expose only the actual previous-page direction");
    auto changedCore=coreSlide;changedCore[6].tutorialIllustrationTexture="img_ingame_cs_STEAM_unreviewed";
    coreReader.Update(BuildScreen(changedCore));
    require(coreReader.Repeat().find(L"Illustration description unavailable")!=std::wstring::npos&&
        coreReader.ReadHelp().find(L"red crystal")==std::wstring::npos,
        "An unknown replacement must remove the old Core description from current commands");
    changedCore[6].tutorialIllustrationTexture="img_outgame_CS_STEAM_00_01";
    coreReader.Update(BuildScreen(changedCore));
    require(coreReader.ReadScreen().find(L"Illustration description unavailable")!=std::wstring::npos&&
        coreReader.ReadScreen().find(L"enlarged")==std::wstring::npos,
        "Combat must not use System descriptions after gaining its own image table");
    auto wrongSystem=coreSlide;
    for(auto& p:wrongSystem)if(p.tutorialWindowOwner){p.tutorialKind=1;p.tutorialState=5;p.tutorialPageReady=false;}
    wrongSystem[2].path="Null_window_all/TextBox_sentence_outgame";
    coreReader.Update(BuildScreen(wrongSystem));
    require(coreReader.ReadScreen().find(L"Illustration description unavailable")!=std::wstring::npos&&
        coreReader.ReadScreen().find(L"red crystal")==std::wstring::npos,
        "System must not inherit a Combat description from a same-name bound texture");
    for(int mismatch=0;mismatch<3;++mismatch) {
        changedCore=coreSlide;
        if(mismatch==0)changedCore[6].tutorialPage=0;
        if(mismatch==1)changedCore[6].tutorialWindowEpoch=6;
        if(mismatch==2)changedCore[6].owner=3000;
        coreReader.Update(BuildScreen(changedCore));
        require(coreReader.ReadScreen().find(L"red crystal")==std::wstring::npos,
            "A previous page, opening or foreign owner cannot contribute a reviewed Core picture");
    }
    FrameStore coreFrames;coreFrames.Begin();for(const auto& p:coreSlide)coreFrames.Record(p);coreFrames.Complete(110);
    auto cachedCore=coreFrames.Snapshot(111);coreReader.Update(BuildScreen(cachedCore));
    require(coreReader.ReadHelp().find(L"red crystal")!=std::wstring::npos,"The cached Core revocation fixture must initially contain a valid picture");
    WithholdTutorialIllustrations(cachedCore,true);coreReader.Observe(BuildScreen(cachedCore),112);
    require(coreReader.Repeat().find(L"Illustration description unavailable")!=std::wstring::npos&&
        coreReader.ReadHelp().find(L"red crystal")==std::wstring::npos&&coreReader.ReadScreen().find(L"Now, try it for yourself")!=std::wstring::npos,
        "A sampler override must revoke a cached Core illustration while preserving valid instruction text");
    }
    auto unsettledCombatPage=combatSlide;
    for(auto& p:unsettledCombatPage)p.tutorialPageReady=false;
    require(BuildScreen(unsettledCombatPage).items.empty(),"Expired or unsettled Combat page details must retain window quarantine and withhold the underlying HUD");
    auto wrongCombatBody=combatSlide[2];wrongCombatBody.pointer=2020;wrongCombatBody.tutorialKind=1;wrongCombatBody.lastSeen=110;
    wrongCombatBody.path="Null_window_all/TextBox_sentence_outgame";wrongCombatBody.text=L"Foreign System sentence";combatSlide.push_back(wrongCombatBody);
    combatSlideReader.Update(BuildScreen(combatSlide));
    require(combatSlideReader.ReadScreen().find(L"Foreign System")==std::wstring::npos,"A different controller kind cannot supply a Combat instruction sentence");
    combatSlide.pop_back();combatSlide[2].tutorialPage=1;combatSlide[2].text=L"Stale instruction";
    combatSlideReader.Update(BuildScreen(combatSlide));
    require(combatSlideReader.ReadScreen().find(L"Explanation unavailable")!=std::wstring::npos&&combatSlideReader.ReadScreen().find(L"Stale instruction")==std::wstring::npos,
        "A Combat instruction from another page must be rejected even when its owner matches");
    combatSlide[2].tutorialPage=0;combatSlide[2].text=L"Push ^00~DRAW_TEXTURE,TEXTURE_999~ to move.";
    combatSlideReader.Update(BuildScreen(combatSlide));
    require(combatSlideReader.ReadScreen().find(L"Explanation unavailable")!=std::wstring::npos&&combatSlideReader.ReadScreen().find(L"999")==std::wstring::npos,
        "An unresolved control in a Combat instruction must not be silently dropped or expose a texture ID");
    for(auto& p:combatSlide)if(p.tutorialWindowOwner)p.tutorialState=8;
    require(BuildScreen(combatSlide).items.empty(),"An instruction receipt from outside Combat's active lesson state must withhold its page and underlying HUD");
    // Exact native paths captured from the original Free Edition title menu.
    std::vector<NativePane> panes={
        picture(1,"Null_menu_anime/Null_menu_0001/txt_start_normal"),
        picture(2,"Null_menu_anime/Null_menu_0002/txt_option_select"),
        picture(3,"Null_menu_anime/Null_menu_0003/txt_store_normal"),
        picture(4,"Null_menu_anime/Null_menu_0004/txt_arcade_normal")};
    Reader reader;auto title=BuildScreen(panes);
    require(title.title==L"Title menu","Title picture labels must identify the actual title menu");
    require(reader.Update(title)==L"Title menu. Options","Title focus must be read from the selected picture");
    require(reader.ReadScreen()==L"Title menu. Start. Options. Store. Quit","Free Edition arcade-named pane actually displays Quit");
    // The last selected pane may survive briefly in the observer's cache.
    panes.push_back(picture(5,"Null_menu_anime/Null_menu_0003/txt_store_select",200));
    require(reader.Update(BuildScreen(panes))==L"Store","Stale focus must not mask the current native selection");
    panes.clear();
    require(BuildScreen(panes).items.empty(),"A closed screen must not retain its labels");
    panes.push_back(picture(6,"other/Null_menu_0004/txt_arcade_select"));
    require(BuildScreen(panes).items.empty(),"Unrelated arcade nodes cannot be relabeled as Quit");
    panes={picture(1,"Null_menu_anime/Null_menu_0001/txt_start_select")};
    panes[0].alpha=0;
    require(BuildScreen(panes).items.empty(),"A transparent title label must not be spoken");
    // Captured Options screen: tab cursor and row cursor are independent.
    panes={picture(11,"Null_option/Null_tab/Null_tab_txt/TextBox_tab_01"),
        picture(12,"Null_option/Null_tab/Null_tab_txt/tab_cursor_01"),
        picture(13,"Null_option/Null_naiyou_all/Null_choise_nomal/Null_koumoku_00/TextBox_item_00"),
        picture(14,"Null_option/Null_naiyou_all/Null_choise_nomal/Null_koumoku_00/Null_choise_00/TextBox_choise_00"),
        picture(15,"Null_option/Null_naiyou_all/Null_choise_nomal/Null_koumoku_00/Null_corsor_00/hand_cursor_00"),
        picture(16,"Null_option/Null_naiyou_all/TextBox_info"),
        picture(17,"Null_keybord_cstm/Null_range/Null_choice_00/TextBox_item_00")};
    panes[0].text=L"Display";panes[2].text=L"Battle UI";panes[3].text=L"Normal";
    panes[5].text=L"Select the battle UI.";panes[6].text=L"\u30ad\u30fc\uff11";
    auto options=BuildScreen(panes);
    require(reader.Update(options)==L"Options. Display. Battle UI. Normal","Option focus must pair the actual row and value");
    require(reader.ReadScreen().find(panes[6].text)==std::wstring::npos,"Inactive keyboard templates cannot leak into Options speech");
    require(reader.ReadHelp()==L"Select the battle UI.","The displayed option explanation must remain readable separately");
    panes[3].text=L"Arcade";
    require(reader.Update(BuildScreen(panes))==L"Battle UI. Arcade","Changing the current option value must speak its new value");
    auto fadingOptions=panes;
    auto brightOption=picture(18,"Null_option/Null_naiyou_all/Null_choise_nomal/Null_koumoku_01/TextBox_item_01");brightOption.text=L"Resolution";
    fadingOptions.push_back(brightOption);fadingOptions[2].alpha=128;
    fadingOptions[2].alphaStableSince=1000;fadingOptions[2].lastSeen=1100;
    auto fadingText=BuildScreen(fadingOptions).items.front().text;
    require(fadingText.find(L"Disabled")==std::wstring::npos&&fadingText.find(L"Dimmed")==std::wstring::npos,"An option fading in cannot be declared disabled or dimmed");
    fadingOptions[2].lastSeen=1600;
    require(BuildScreen(fadingOptions).items.front().text.find(L"Dimmed")!=std::wstring::npos,"A persistently dimmed option must describe the visible styling without guessing its enabled state");
    // 626E80 writes previous/current/next tabs, with current always slot01.
    // Native CMenu focus survives the cursor blink; value-move is a separate
    // flag (Speaker Names cannot be changed while subtitles are off).
    auto nativeOptions=panes;
    auto previousTab=picture(19,"Null_option/Null_tab/Null_tab_txt/TextBox_tab_00");previousTab.text=L"Language";
    nativeOptions.push_back(previousTab);
    nativeOptions[1].name="tab_cursor_00";nativeOptions[1].path="Null_option/Null_tab/Null_tab_txt/tab_cursor_00";
    nativeOptions[4].alpha=0;
    for(auto& p:nativeOptions){p.optionsState=4;p.optionsTab=0;p.optionsRow=0;p.optionsMainOwner=1000;}
    nativeOptions[2].optionsValueEnabled=0;
    Reader optionReader;auto nativeScreen=BuildScreen(nativeOptions);
    require(optionReader.Update(nativeScreen)==L"Options. Display. Battle UI. Arcade. Disabled","Options must use current tab01, native focus and verified value-move flag during cursor blinks");
    auto otherOwner=picture(20,"Null_option/Null_naiyou_all/Null_choise_nomal/Null_koumoku_00/Null_choise_00/TextBox_choise_00");
    otherOwner.owner=9000;otherOwner.text=L"Wrong layout";nativeOptions.push_back(otherOwner);
    require(optionReader.ReadScreen()==L"Options. Display. Battle UI. Arcade. Disabled. Select the battle UI. Previous tab opens Accessibility.",
        "Read Screen must retain the displayed value and the route to Accessibility");
    require(optionReader.Update(BuildScreen(nativeOptions)).empty()&&optionReader.ReadScreen().find(L"Wrong layout")==std::wstring::npos,"Another layout cannot replace the active Options row value");
    nativeOptions[2].optionsValueEnabled=1;
    require(optionReader.Update(BuildScreen(nativeOptions))==L"Battle UI. Arcade","Re-enabling the focused native value must remove Disabled");
    nativeOptions[3].text.clear();
    require(optionReader.Update(BuildScreen(nativeOptions))==L"Battle UI. Value unavailable","An empty Options value cannot silently omit the missing information");
    nativeOptions[3].text=L" \r\n";
    require(optionReader.Update(BuildScreen(nativeOptions)).empty()&&optionReader.ReadScreen().find(L"Battle UI. Value unavailable")!=std::wstring::npos,"Whitespace-only Options values must remain explicitly unavailable");
    nativeOptions[0].optionsState=5;
    require(BuildScreen(nativeOptions).items.empty(),"A tab-change animation cannot pair the newly captured tab with previous page words");
    nativeOptions[0].optionsState=4;
    auto tabLeft=picture(21,"Null_option/Null_tab/TextBox_tab_l1");tabLeft.text=L"Q";
    auto tabRight=picture(22,"Null_option/Null_tab/TextBox_tab_r1");tabRight.text=L"E";
    nativeOptions.insert(nativeOptions.end(),{tabLeft,tabRight});optionReader.Update(BuildScreen(nativeOptions));
    require(optionReader.ReadHelp().find(L"Q Previous tab. E Next tab")!=std::wstring::npos,"Options help must expose the actual displayed tab-switch keys");
    auto keyAnchor=nativeOptions[0];keyAnchor.text=L"Keyboard and Mouse Settings";keyAnchor.optionsTab=4;keyAnchor.optionsRow=30;keyAnchor.optionsColumn=2;keyAnchor.optionsScroll=17;
    auto keyHelp=panes[5];keyHelp.text=L"Select the item you want to change.";
    auto keyAction=picture(23,"Null_keybord_cstm/Null_range/Null_choice_13/TextBox_item_13");keyAction.owner=2100;keyAction.text=L"Chat On/Off: Player 3";
    keyAction.optionsMainOwner=1000;keyAction.optionsState=4;keyAction.optionsTab=4;keyAction.optionsRow=30;keyAction.optionsColumn=2;keyAction.optionsScroll=17;
    keyAction.optionsBindings={DisplayedBinding{230,L"W",true},DisplayedBinding{231,L"",true},DisplayedBinding{232,L"Left mouse button",true}};
    auto keyHeader1=picture(24,"Null_keybord_cstm/TextBox_title_0000");keyHeader1.owner=2100;keyHeader1.text=L"Keyboard 1";keyHeader1.optionsMainOwner=1000;
    auto keyHeader2=picture(25,"Null_keybord_cstm/TextBox_title_0001");keyHeader2.owner=2100;keyHeader2.text=L"Keyboard 2";keyHeader2.optionsMainOwner=1000;
    auto mouseHeader=picture(26,"Null_keybord_cstm/TextBox_title_0002");mouseHeader.owner=2100;mouseHeader.text=L"Mouse";mouseHeader.optionsMainOwner=1000;
    std::vector<NativePane> keyOptions={keyAnchor,keyHelp,keyAction,keyHeader1,keyHeader2,mouseHeader};Reader keyReader;
    require(keyReader.Update(BuildScreen(keyOptions))==L"Options. Keyboard and Mouse Settings. Chat On/Off: Player 3. Mouse. Left mouse button","The scrolled keyboard grid must select absolute row30, visible row13 and Mouse column");
    require(keyReader.ReadScreen().find(L"Keyboard 2. Unassigned")!=std::wstring::npos,"A verified empty native binding cell must read as Unassigned");
    keyOptions[2].optionsBindings[1].known=false;keyReader.Update(BuildScreen(keyOptions));
    require(keyReader.ReadScreen().find(L"Keyboard 2. Binding unavailable")!=std::wstring::npos,"A failed binding read cannot be called Unassigned");
    keyOptions[2].optionsBindings[1]={231,L"^00~DRAW_TEXTURE,TEXTURE_999~",true};keyReader.Update(BuildScreen(keyOptions));
    require(keyReader.ReadScreen().find(L"Keyboard 2. Binding unavailable")!=std::wstring::npos&&keyReader.ReadScreen().find(L"TEXTURE")==std::wstring::npos,"An unresolved binding glyph cannot be spoken as its internal texture number");
    keyOptions[2].path="Null_base_csl/Null_keybord_cstm/Null_range/Null_choice_13/TextBox_item_13";
    require(keyReader.Update(BuildScreen(keyOptions)).empty()&&keyReader.Repeat()==L"Chat On/Off: Player 3. Mouse. Left mouse button","A verified keyboard owner cannot lose its row when a diagram variant adds a root group");
    auto wrongKeyAction=keyAction;wrongKeyAction.pointer=27;wrongKeyAction.optionsMainOwner=9000;wrongKeyAction.text=L"Wrong keyboard layout";keyOptions.push_back(wrongKeyAction);keyReader.Update(BuildScreen(keyOptions));
    require(keyReader.ReadScreen().find(wrongKeyAction.text)==std::wstring::npos,"A keyboard template from another Options owner cannot leak into the grid");
    keyOptions[0].optionsState=0xB;keyOptions[1].text=L"Press the button or key you want to assign.";
    require(keyReader.Update(BuildScreen(keyOptions)).find(keyOptions[1].text)!=std::wstring::npos,"Binding capture must announce the actual displayed request");
    auto languageAnchor=nativeOptions[0];languageAnchor.text=L"Language";languageAnchor.optionsTab=9;languageAnchor.optionsRow=0;
    auto languageLabel=panes[2];languageLabel.text=L"Text Language";languageLabel.optionsMainOwner=1000;languageLabel.optionsState=4;languageLabel.optionsTab=9;languageLabel.optionsRow=0;
    auto languageValue=picture(28,"Null_option/Null_naiyou_all/txt_setting_gengo_00");languageValue.texture="txt_setting_gengo_11";
    Reader languageReader;languageReader.Update(BuildScreen({languageAnchor,languageLabel,languageValue}));
    require(languageReader.Repeat()==L"Text Language. English","Language values must come from the image bound to that row");
    languageValue.texture="txt_setting_gengo_17";languageReader.Update(BuildScreen({languageAnchor,languageLabel,languageValue}));
    require(languageReader.Repeat()==L"Text Language. Value unavailable","An unreviewed language image cannot acquire a guessed name");
    // Common dialog paths are taken from C01_Window.kscl. A modal sits above
    // the still-drawn Options layout and must take speech precedence.
    auto body=picture(30,"all/choice/TextBox_4line");body.owner=3000;body.text=L"Reset these settings?";body.textPane=true;body.opaqueAncestors=true;
    auto yes=picture(31,"all/btn_choice_01/TextBox_choice_01");yes.owner=3000;yes.text=L"Yes";yes.textPane=true;yes.opaqueAncestors=true;
    auto no=picture(32,"all/btn_choice_02/TextBox_choice_02");no.owner=3000;no.text=L"No";no.textPane=true;no.opaqueAncestors=true;
    auto cursor=picture(33,"Null_window/choice/cursor_choice_02/Null_hand_cursor_0001/hand_cursor_0001");cursor.owner=3000;
    panes.insert(panes.end(),{body,yes,no,cursor});
    NativeDialogReceipt dialogReceipt;dialogReceipt.pointer=2900;dialogReceipt.owner=3000;dialogReceipt.body=30;
    dialogReceipt.state=2;dialogReceipt.kind=2;dialogReceipt.phase=8;dialogReceipt.selection=1;dialogReceipt.epoch=1;dialogReceipt.submitted=true;dialogReceipt.fresh=true;
    auto modal=BuildScreen(panes,{},dialogReceipt);
    require(modal.modal&&modal.id,"Blocking dialogs must override menus drawn underneath them");
    auto spoken=reader.Update(modal);
    require(spoken.find(L"Reset these settings?")!=std::wstring::npos&&spoken.find(L"Selected No")!=std::wstring::npos,"A dialog must announce its body and initial selected choice");
    require(spoken.find(L"Battle UI")==std::wstring::npos,"Underlying menu text cannot leak into the modal");
    require(reader.Repeat()==L"No","Repeating a dialog selection must use the settled native controller");
    // English ModeSelect labels were read from the original KSLT image pixels.
    auto online=picture(40,"Null_mode_anime/Null_mode_0000/Null_mode_normal/txt_mode_0000");online.texture=std::string("txt_mode_01_normal").substr(0,16);
    auto offline=picture(41,"Null_mode_anime/Null_mode_0001/Null_mode_normal/txt_mode_0001");offline.texture="txt_mode_02_normal";
    auto selected=picture(42,"Null_mode_anime/Null_mode_select/txt_mode_select");selected.texture="txt_mode_02";
    auto modeHelp=picture(43,"Null_mode_anime/TextBox_mode_info");modeHelp.text=L"Play against computer opponents.";
    panes={online,offline,selected,modeHelp};
    auto modes=BuildScreen(panes);
    require(reader.Update(modes)==L"Main menu. Offline Modes","Baked mode labels and selected textures must be spoken");
    require(reader.ReadScreen()==L"Main menu. Online Modes. Offline Modes. Play against computer opponents.","Selected and normal copies of a label must not duplicate speech");
    require(reader.ReadHelp()==modeHelp.text,"Mode help must come from the displayed native text");
    Reader modeAnimation;
    modeAnimation.Update(BuildScreen({selected,modeHelp}));
    auto fadingMode=offline;fadingMode.lastSeen=110;
    require(modeAnimation.Update(BuildScreen({selected,fadingMode,modeHelp})).empty(),"Normal and selected images of one mode must share one selection identity during entry animation");
    selected.texture="txt_mode_17";online.texture="txt_mode_16_normal";offline.texture="txt_mode_17_normal";
    panes={online,offline,selected,modeHelp};
    require(reader.Update(BuildScreen(panes))==L"Sparring Match","Submenus must use the texture actually selected, not a fixed index table");
    auto unknown=picture(50,"unrelated/txt_mode_select");unknown.texture="txt_mode_99";
    require(BuildScreen({unknown}).items.empty(),"Unmapped images cannot get guessed labels");
    // Actual Offline Modes screen reached with Enter in the Steam Free Edition.
    auto gauntlet=picture(51,"Null_mode_normal/Null_mode_anime/Null_mode_0003/txt_mode_0003");gauntlet.texture="txt_mode_16_normal";
    auto sparring=picture(52,"Null_mode_normal/Null_mode_anime/Null_mode_0004/txt_mode_0004");sparring.texture="txt_mode_17_normal";
    auto submenuFocus=picture(53,"Null_mode_select/Null_select/txt_mode_select");submenuFocus.texture="txt_mode_16";
    auto submenuHelp=picture(54,"Null_mode_select/Null_select/TextBox_mode_info");submenuHelp.text=L"Fight a series of matches with AI opponents.";
    panes={gauntlet,sparring,submenuFocus,submenuHelp};
    require(reader.Update(BuildScreen(panes))==L"Gauntlet Mode","The actual offline submenu selection must be spoken from its selected texture");
    require(reader.ReadScreen()==L"Main menu. Gauntlet Mode. Sparring Match. Fight a series of matches with AI opponents.","All visible offline submenu labels must remain readable");
    submenuFocus.texture="txt_mode_17";panes={gauntlet,sparring,submenuFocus,submenuHelp};
    require(reader.Update(BuildScreen(panes))==L"Sparring Match","Changing the offline submenu selection must speak its new label");
    auto offlineHeader=picture(55,"header/hdr_txt");offlineHeader.texture="hdr_txt_offlinebattle";offlineHeader.owner=9000;
    panes.push_back(offlineHeader);
    require(reader.Update(BuildScreen(panes))==L"Offline Modes. Sparring Match","The verified visible offline header must identify its submenu");
    // Live Free Edition main carousel is distinct from the P_A04 submenu.
    auto carousel=picture(60,"Null_ALL/Null_anime/txt_mode_dummy");carousel.texture="txt_mode_03";
    auto shadow=picture(61,"Null_ALL/Null_anime/txt_mode_dummy_shadow");shadow.texture="txt_mode_01";shadow.lastSeen=200;
    auto carouselHelp=picture(62,"Null_ALL/Null_info/TextBox_menu_info");carouselHelp.text=L"Discover what transpired in this land by expending memoria to recover memories and relive battles.";
    panes={carousel,shadow,carouselHelp};
    require(reader.Update(BuildScreen(panes))==L"Mode Selection. Story Mode","The Free Edition carousel must read its current label, not its shadow");
    require(reader.ReadHelp()==carouselHelp.text,"The Free Edition description must be read from its displayed text");
    carousel.texture="txt_mode_01";panes={carousel,shadow,carouselHelp};
    require(reader.Update(BuildScreen(panes))==L"Online Modes","Changing the same native carousel pane must announce the new label");
    // Actual connection popup body has root 'all', alongside a Null_window frame.
    auto connection=picture(70,"all/Txt_only/TextBox_9line");connection.owner=5000;connection.text=L"Connecting to network...";connection.textPane=true;connection.opaqueAncestors=true;
    auto frame=picture(71,"Null_window/black_window_base");frame.owner=5000;
    panes.insert(panes.end(),{connection,frame});
    auto connectionReceipt=dialogReceipt;connectionReceipt.pointer=4900;connectionReceipt.owner=5000;connectionReceipt.body=70;
    connectionReceipt.kind=4;connectionReceipt.phase=0xC;connectionReceipt.timed=0;
    auto connectionScreen=BuildScreen(panes,{},connectionReceipt);
    require(connectionScreen.modal&&reader.Update(connectionScreen)==L"Message. Connecting to network...","A connection overlay must override the still-drawn main menu");
    // Rules screen captured from Sparring Match. Labels are image textures;
    // each current value and its hand cursor share a real native row ancestor.
    auto rulesHeader=picture(80,"header/hdr_txt");rulesHeader.texture="hdr_txt_mode_freebtl";
    auto format=picture(81,"Null_menu/Null_menu_0011/Txt_menu_0011");format.text=L"Standard Match";
    auto formatLabel=picture(82,"Null_menu/Null_menu_0011/head_base_0011/txt_head_0011");formatLabel.texture="txt_head_rules";
    auto rulesCursor=picture(83,"Null_menu/Null_menu_0011/Null_hand_cursor_0011/hand_cursor_0011");
    auto rounds=picture(84,"Null_menu/Null_menu_0012/Txt_menu_0012");rounds.text=L"Single Match";
    auto roundsLabel=picture(85,"Null_menu/Null_menu_0012/head_base_0012/txt_head_0012");roundsLabel.texture="txt_head_round";
    auto length=picture(86,"Null_menu/Null_menu_0013/Txt_menu_0013");length.text=L"4 min.";
    auto lengthLabel=picture(87,"Null_menu/Null_menu_0013/head_base_0013/txt_head_0013");lengthLabel.texture="txt_head_time";
    auto ruling=picture(88,"Null_menu/Null_menu_0014/Txt_menu_0014");ruling.text=L"Both Parties Lose";
    auto rulingLabel=picture(89,"Null_menu/Null_menu_0014/head_base_0014/txt_head_0014");rulingLabel.texture="txt_head_timeup";
    auto rulesTitle=picture(90,"Null_menu/txt_title_rules");rulesTitle.texture="txt_title_rules";
    auto rulesHelp=picture(91,"message_window/mes_win_a/fnt_mes");rulesHelp.text=L"Set the rules and participating characters.";
    panes={rulesHeader,format,formatLabel,rulesCursor,rounds,roundsLabel,length,lengthLabel,ruling,rulingLabel,rulesTitle,rulesHelp};
    require(reader.Update(BuildScreen(panes))==L"Sparring Match. Rules. Format. Standard Match","Sparring rules must announce their selected label and displayed value");
    require(reader.ReadScreen().find(L"Rounds. Single Match")!=std::wstring::npos&&reader.ReadScreen().find(L"Time-Up Ruling. Both Parties Lose")!=std::wstring::npos,"Rule image labels must be paired with the same native row values");
    rulesCursor.path="Null_menu/Null_menu_0012/Null_hand_cursor_0012/hand_cursor_0012";rulesCursor.name="hand_cursor_0012";
    panes[3]=rulesCursor;
    require(reader.Update(BuildScreen(panes))==L"Rounds. Single Match","The actual cursor row must drive rule selection speech");
    panes[4].text=L"Best of Three";
    require(reader.Update(BuildScreen(panes))==L"Rounds. Best of Three","Changing a selected rule must announce the displayed value");
    // Current prompts from the captured Rules screen use the actual rendered
    // glyph names, including the user's confirm/cancel swap.
    SetRenderedIconName(3,L"BUTTON_DECIDE",L"B");
    SetRenderedIconName(3,L"BUTTON_CANCEL",L"A");
    SetRenderedIconName(3,L"BUTTON_SQUARE",L"X");
    auto caption=picture(92,"Null_caption_all/Null_caption_01/TextBox_01");caption.owner=6000;
    caption.text=L"^00~DRAW_TEXTURE,BUTTON_DECIDE~ Confirm ^00~DRAW_TEXTURE,BUTTON_CANCEL~ Return";
    auto proceed=picture(93,"info_base_0000/TextBox_next");proceed.text=L"^00~DRAW_TEXTURE,BUTTON_SQUARE~ Proceed to Match";
    panes.insert(panes.end(),{caption,proceed});reader.Update(BuildScreen(panes));
    require(reader.ReadScreen().find(L"X Proceed to Match")!=std::wstring::npos&&reader.ReadScreen().find(L"B Confirm A Return")!=std::wstring::npos,"Rules read-screen must include its displayed action prompts and current glyphs");
    require(reader.ReadHelp().find(L"Set the rules and participating characters.")==0&&reader.ReadHelp().find(L"B Confirm A Return")!=std::wstring::npos,"Rules help must include the actual footer controls");
    panes.back().alpha=0;reader.Update(BuildScreen(panes));
    require(reader.ReadScreen().find(L"Proceed to Match")==std::wstring::npos,"Hidden action prompts cannot remain in screen speech");
    auto ruleOne=picture(100,"Null_btlrule/Null_btlrule_menu/Null_menu_0000/Txt_rule_0000");ruleOne.owner=7000;ruleOne.text=L"Single Match";
    auto ruleThree=picture(101,"Null_btlrule/Null_btlrule_menu/Null_menu_0001/Txt_rule_0001");ruleThree.owner=7000;ruleThree.text=L"Best of 3";
    auto ruleFive=picture(102,"Null_btlrule/Null_btlrule_menu/Null_menu_0002/Txt_rule_0002");ruleFive.owner=7000;ruleFive.text=L"Best of 5";
    auto choiceCursor=picture(103,"Null_btlrule/Null_btlrule_menu/Null_menu_0000/hand_cursor_0000");choiceCursor.owner=7000;
    auto choiceHelp=picture(104,"Null_btlrule/Null_rurle_info/Txt_info");choiceHelp.owner=7000;
    choiceHelp.text=L"The default setting, where a single match determines the victor, or ends in a tie if time runs out.";
    panes.insert(panes.end(),{ruleOne,ruleThree,ruleFive,choiceCursor,choiceHelp});
    auto choices=BuildScreen(panes);auto choicesSpeech=reader.Update(choices);
    require(choices.modal&&choices.title==L"Rounds"&&reader.Repeat()==L"Single Match","Rule choices must take focus over the unchanged Rules list behind them");
    require(choicesSpeech.find(L"Best of 5")!=std::wstring::npos&&choicesSpeech.find(L"Selected Single Match")!=std::wstring::npos,"Rule choices must read the displayed alternatives and native initial selection");
    require(reader.ReadScreen().find(L"Format. Standard Match")==std::wstring::npos,"The Rules list behind a choice panel cannot leak into that panel's speech");
    panes[panes.size()-2].path="Null_btlrule/Null_btlrule_menu/Null_menu_0001/hand_cursor_0001";
    panes[panes.size()-2].name="hand_cursor_0001";
    require(reader.Update(BuildScreen(panes))==L"Best of 3","The choice panel's cursor must drive its own selection speech");
    require(reader.ReadHelp().find(L"The default setting,")==0&&reader.ReadHelp().find(L"B Confirm A Return")!=std::wstring::npos,"Choice explanations and current displayed controls must be available with Help");
    // The background Rules hand briefly disappears during its idle animation.
    // The open popup is still Rounds; this must not restart its announcement.
    panes[3].alpha=0;
    require(BuildScreen(panes).title==L"Rounds","A blinking background hand cannot rename the open Rounds popup");
    require(reader.Update(BuildScreen(panes)).empty(),"A background hand animation cannot repeat the popup explanation");
    // Player card and its native loadout rows, captured at PID99032.
    auto playerCard=picture(110,"Null_all/Null_window_anime_0004/Null_window_0004/txt_plate_0004");playerCard.texture="txt_plate_1";
    auto youPlate=picture(111,"Null_all/Null_window_anime_0004/Null_window_0004/com_plt_0004");youPlate.texture="you_plt";
    auto character=picture(112,"Null_menu/Null_menu_0000/Txt_menu_0000");character.text=L"Warrior of Light";
    auto characterLabel=picture(113,"Null_menu/Null_menu_0000/head_base_0000/txt_head_0000");characterLabel.texture="txt_head_character";
    auto characterCursor=picture(114,"Null_menu/Null_menu_0000/Null_hand_cursor_0000/hand_cursor_0000");
    auto hp=picture(115,"Null_menu/Null_menu_0002/Txt_menu_0002");hp.text=L"Shining Wave";
    auto hpLabel=picture(116,"Null_menu/Null_menu_0002/head_base_0002/txt_head_0002");hpLabel.texture="txt_head_hp";
    auto ex=picture(117,"Null_menu/Null_menu_0009/Txt_menu_0009");ex.text=L"EX Skill Set A";
    auto exLabel=picture(118,"Null_menu/Null_menu_0009/head_base_0009/txt_head_0009");exLabel.texture="txt_head_skillset";
    auto mighty=picture(119,"Null_menu/Null_menu_0009/set2_base_0009/TextBox_set2_0009_0");mighty.text=L"Mighty Strikes";
    auto skin=picture(120,"Null_menu/Null_menu_0010/Txt_menu_0010");skin.text=L"Skin Set A";
    auto skinLabel=picture(121,"Null_menu/Null_menu_0010/head_base_0010/txt_head_0010");skinLabel.texture="txt_head_skinset";
    auto chat=picture(122,"Null_menu/Null_menu_0008/Txt_menu_0008");chat.text=L"Chat Set A";
    auto chatLabel=picture(123,"Null_menu/Null_menu_0008/head_base_0008/txt_head_0008");chatLabel.texture="txt_head_chat";
    panes={rulesHeader,playerCard,youPlate,character,characterLabel,characterCursor,hp,hpLabel,ex,exLabel,mighty,skin,skinLabel,chat,chatLabel,rulesHelp,caption};
    auto participant=BuildScreen(panes);
    require(reader.Update(participant)==L"Sparring Match. Participant 1. You. Character. Warrior of Light","The focused player card must identify its participant and selected loadout row");
    auto loadoutSpeech=reader.ReadScreen();
    require(loadoutSpeech.find(L"HP Attack. Shining Wave")!=std::wstring::npos&&loadoutSpeech.find(L"EX Skills. EX Skill Set A. Mighty Strikes")!=std::wstring::npos,"Loadout labels must pair with their actual values and subordinate skill names");
    require(loadoutSpeech.find(L"EX Skills")<loadoutSpeech.find(L"Skin Set")&&loadoutSpeech.find(L"Skin Set")<loadoutSpeech.find(L"Chat Messages"),"Loadout rows must follow their verified displayed order rather than internal numeric IDs");
    // The right-side chooser must suppress the loadout still drawn behind it.
    auto chooseWarrior=picture(130,"Null_all/Null_position/Null_customize_menu/Null_menu_0001/Txt_menu_chr_0001");chooseWarrior.owner=8000;chooseWarrior.text=L"Warrior of Light";
    auto chooseGarland=picture(131,"Null_all/Null_position/Null_customize_menu/Null_menu_0002/Txt_menu_chr_0002");chooseGarland.owner=8000;chooseGarland.text=L"Garland";
    auto chooseTifa=picture(132,"Null_all/Null_position/Null_customize_menu/Null_menu_0016/Txt_menu_chr_0016");chooseTifa.owner=8000;chooseTifa.text=L"Tifa Lockhart";
    auto chooseHand=picture(133,"Null_all/Null_position/Null_customize_menu/Null_menu_0001/hand_cursor_0001");chooseHand.owner=8000;
    auto tifaLock=picture(134,"Null_all/Null_position/Null_customize_menu/Null_menu_0016/icon_lock_0016");tifaLock.owner=8000;tifaLock.texture="icon_lock";
    panes.insert(panes.end(),{chooseWarrior,chooseGarland,chooseTifa,chooseHand,tifaLock});
    auto roster=BuildScreen(panes);reader.Update(roster);
    require(roster.modal&&roster.title==L"Character"&&reader.Repeat()==L"Warrior of Light","The character chooser must announce its own native cursor selection");
    require(reader.ReadScreen().find(L"Tifa Lockhart. Locked")!=std::wstring::npos,"A displayed lock icon must be included with its character name");
    require(reader.ReadScreen().find(L"Shining Wave")==std::wstring::npos,"Background loadout text cannot leak into the character chooser");
    panes[panes.size()-2].path="Null_all/Null_position/Null_customize_menu/Null_menu_0002/hand_cursor_0002";panes[panes.size()-2].name="hand_cursor_0002";
    require(reader.Update(BuildScreen(panes))==L"Garland","Character selection changes must announce the actual native row name");
    panes.back().alpha=0;reader.Update(BuildScreen(panes));
    require(reader.ReadScreen().find(L"Tifa Lockhart. Locked")==std::wstring::npos,"A hidden lock icon cannot be reported as present");
    // Stage selection keeps the same CLayout and picture addresses while the
    // selected stage texture changes. These names match the inspected images.
    auto stageHeader=picture(140,"header/hdr_txt");stageHeader.texture="hdr_txt_stage_sele";
    auto stageName=picture(141,"Null_stage_info/chr_inf_plt/fnt_stg_l");stageName.owner=9000;stageName.texture="fnt_stg_l_S01_00";
    auto stageDescription=picture(142,"Null_stage_info/chr_inf_plt/TextBox_stg_dtl");stageDescription.owner=9000;
    stageDescription.text=L"The warriors of light began their adventure on this grassland, looking across the vast lake and back upon Castle Cornelia.";
    auto stageHelp=picture(143,"message_window/mes_win_a/fnt_mes");stageHelp.text=L"Select a stage.";
    panes={stageHeader,stageName,stageDescription,stageHelp,caption,chooseWarrior};panes.back().alpha=0;
    reader.Update(BuildScreen(panes));
    require(reader.Repeat()==L"Cornelia","Image stage names must become the current native selection rather than remain silent");
    require(reader.ReadScreen().find(L"Castle Cornelia.")!=std::wstring::npos&&reader.ReadHelp().find(L"Castle Cornelia.")!=std::wstring::npos,"The current stage description must be available in screen and help speech");
    panes[1].texture="fnt_stg_l_S02_00";
    panes[2].text=L"This palace is as grotesque as its netherworldly origins.";
    require(reader.Update(BuildScreen(panes))==L"Pandaemonium","A changed stage texture at the same native address must announce the new selected stage");
    auto staleDescription=stageDescription;staleDescription.pointer=144;staleDescription.owner=9100;staleDescription.text=L"Stale offscreen description";
    panes.push_back(staleDescription);reader.Update(BuildScreen(panes));
    require(reader.ReadScreen().find(L"Stale offscreen")==std::wstring::npos,"Stage details must come from the same active stage-info layout");
    auto stageSize=picture(145,"Null_stage_info/chr_inf_plt/Null_info_guage_width/guage_stg_00");stageSize.owner=9000;
    stageSize.texture="guage_stg";stageSize.valueSourceTexture="fnt_stg_l_S02_00";stageSize.displayedValue=5;
    auto stageVerticality=picture(146,"Null_stage_info/chr_inf_plt/Null_info_guage_hight/guage_stg_01");stageVerticality.owner=9000;
    stageVerticality.texture="guage_stg";stageVerticality.valueSourceTexture="fnt_stg_l_S02_00";stageVerticality.displayedValue=4;
    panes.insert(panes.end(),{stageSize,stageVerticality});reader.Update(BuildScreen(panes));
    require(reader.Repeat()==L"Pandaemonium. Size 5 of 5. Verticality 4 of 5","The current selection must include its actual displayed gauge values");
    panes[1].texture="fnt_stg_l_S05_00";
    reader.Update(BuildScreen(panes));
    require(reader.Repeat().find(L"Size unavailable")!=std::wstring::npos&&reader.Repeat().find(L"5 of 5")==std::wstring::npos,"A changed stage image must not inherit stale gauge values");
    panes[panes.size()-2].valueSourceTexture="fnt_stg_l_S05_00";panes[panes.size()-2].displayedValue=1;
    panes.back().valueSourceTexture="fnt_stg_l_S05_00";panes.back().displayedValue=5;
    require(reader.Update(BuildScreen(panes))==L"Interdimensional Rift. Size 1 of 5. Verticality 5 of 5","A displayed gauge update must produce the new complete selection");
    panes.back().alpha=0;reader.Update(BuildScreen(panes));
    require(reader.Repeat().find(L"Verticality")==std::wstring::npos,"A hidden stage bar cannot be announced from its cached display value");
    panes.back().alpha=255;panes.back().displayedValue=9;reader.Update(BuildScreen(panes));
    require(reader.Repeat().find(L"Verticality unavailable")!=std::wstring::npos,"An out-of-range display value must be explicit rather than fabricated or clipped");
    panes[0].alpha=0;
    require(BuildScreen(panes).title!=L"Stage Selection","A hidden Stage Selection header cannot identify another active menu as stage selection");
    auto logo=picture(94,"logo_sqex");logo.texture="logo_sqex";
    require(reader.Update(BuildScreen({logo}))==L"Square Enix","The visible startup company logo must be announced");
    logo.path=logo.name="logo_kt";logo.texture="logo_kt_kokugai";
    require(reader.Update(BuildScreen({logo}))==L"Koei Tecmo Games","The second startup logo must be announced from its reviewed image");
    logo.path=logo.name="logo_tn";logo.texture="logo_tn";
    require(reader.Update(BuildScreen({logo}))==L"Team Ninja","The Team Ninja startup logo must be announced");
    logo.alpha=0;
    require(BuildScreen({logo}).items.empty()&&BuildScreen({logo}).title.empty(),"Transparent startup logos cannot be announced");
    auto opening=BuildScreen({},NativePresentation{9000,true});
    require(reader.Update(opening)==L"Opening sequence","The active native opening mode must identify the opening sequence");
    require(BuildScreen({},NativePresentation{}).title.empty(),"An inactive opening mode cannot retain its announcement");
    auto titleDuringTransition=picture(105,"Null_menu_anime/Null_menu_0001/txt_start_select");
    require(BuildScreen({titleDuringTransition},NativePresentation{9000,true}).title==L"Title menu","A rendered title menu takes priority over a recently observed opening mode");
    // Live Briefing card and shared footer paths. The badge is decoded from
    // its rendered UV cell; the card suffix is a display slot, not a player id.
    auto briefingHeader=picture(200,"header/hdr_txt");briefingHeader.texture="hdr_txt_brf";
    const std::string card0="Null_position/member_front_000/member_frt_000/member_frt_chg_000/";
    const std::string card1="Null_position/member_front_001/member_frt_001/member_frt_chg_001/";
    auto bp=[&](std::uintptr_t id,const std::string& path){auto p=picture(id,path.c_str());p.owner=10000;return p;};
    auto badge0=bp(201,card0+"plyr_num_000");badge0.texture="plyr_num";badge0.displayedValue=1;
    auto character0=bp(202,card0+"character_000/chr_name_plt_000/txt_chr_name_000");character0.texture="txt_chr_name_p_one100";
    auto player0=bp(203,card0+"player_000/plyr_dtl_plt_name_000/fnt_name_000");player0.text=L"Nameless Player";
    auto rank0=bp(204,card0+"character_000/class_000");rank0.texture="O_class_011";
    auto title0=bp(205,card0+"plyr_dtl_title_000/Text_plyr_dtl_title_000");title0.text=L"Scrimping Saver";
    auto hp0=bp(206,card0+"character_000/plyr_dtl_plt_character_000/txt_hp1_ani_000/fnt_hp_000");hp0.text=L"Shining Wave";
    auto ex0=bp(207,card0+"character_000/plyr_dtl_plt_character_000/fnt_ex1_000");ex0.text=L"Mighty Strikes";
    auto ex1=bp(208,card0+"character_000/plyr_dtl_plt_character_000/fnt_ex2_000");ex1.text=L"Poisonga";
    auto badge1=bp(209,card1+"plyr_num_001");badge1.texture="plyr_num";badge1.displayedValue=2;
    auto character1=bp(210,card1+"character_001/chr_name_plt_001/txt_chr_name_001");character1.texture="txt_chr_name_p_six100";
    auto player1=bp(211,card1+"player_001/plyr_dtl_plt_name_001/fnt_name_001");player1.text=L"Nameless Girl";
    auto ready1=bp(212,"Null_position/member_front_001/member_frt_001/ready_fnt_001");ready1.texture="ready_fnt";
    auto computer1=bp(213,card1+"com_plt_001");computer1.texture="com_plt";
    auto chat1=picture(214,"chat/chat_001/chat_a_001/fnt_chat_a_001");chat1.owner=11000;chat1.text=L"It's a pleasure to meet you.";
    auto briefingStage=picture(215,"stage/stg_stl_dummy/stg_name_plt/txt_stg_name_dummy");briefingStage.texture="txt_stg_name_S01_00";
    auto briefingFooter=picture(216,"Null_caption_all/Null_caption_01/TextBox_01");briefingFooter.text=L"Q Details R Change Battle Set Left mouse button Ready F Change Page";
    auto moveList=picture(217,"Null_command/base_command_btn/TextBox_command");moveList.text=L"Space Move List";
    panes={briefingHeader,badge0,character0,player0,rank0,title0,hp0,ex0,ex1,badge1,character1,player1,ready1,computer1,chat1,briefingStage,briefingFooter,moveList};
    Reader briefingReader;auto briefing=BuildScreen(panes);auto openingBriefing=briefingReader.Update(briefing);
    require(briefing.title==L"Briefing"&&openingBriefing.find(L"Participant 1. Nameless Player. Warrior of Light")!=std::wstring::npos,"Briefing must identify the visible party cards and baked character-name images");
    require(openingBriefing.find(L"Rank Silver E")!=std::wstring::npos&&openingBriefing.find(L"HP Attack Shining Wave. EX 1 Mighty Strikes. EX 2 Poisonga")!=std::wstring::npos,"The Briefing skills need visible labels and their own card's values");
    require(openingBriefing.find(L"Participant 2. Nameless Girl. Terra Branford. Computer. Ready")!=std::wstring::npos,"Visible COM and Ready images must be read on the matching party card");
    require(openingBriefing.find(chat1.text)!=std::wstring::npos&&openingBriefing.find(L"Stage Cornelia")!=std::wstring::npos,"Briefing chat and its selected stage cannot remain silent");
    panes[15].texture="txt_stg_name_S07_00";
    require(briefingReader.Update(BuildScreen(panes))==L"Stage Midgar","Briefing must identify a different stage from its own reviewed English stage-name image");
    require(briefingReader.ReadHelp().find(moveList.text)!=std::wstring::npos&&briefingReader.ReadHelp().find(briefingFooter.text)!=std::wstring::npos,"Briefing screen help must include all displayed navigation controls");
    panes[1].displayedValue=4;
    require(briefingReader.Update(BuildScreen(panes)).find(L"Participant 4.")==0,"A card's player number must follow the rendered badge, not its display-slot suffix");
    panes[2].texture="unknown_character_image";
    require(briefingReader.Update(BuildScreen(panes)).find(L"Character name unavailable")!=std::wstring::npos,"An unreviewed character-name image must be reported rather than guessed or silently omitted");
    panes[1].displayedValue=-1;
    require(briefingReader.Update(BuildScreen(panes)).find(L"Participant number unavailable")!=std::wstring::npos,"An unreadable participant badge cannot be replaced by a guessed slot number");
    auto playerLevel=bp(218,card0+"plyr_page2_000/plyr_dtl_plt_lev_000/fnt_plyr_lev_000");playerLevel.text=L"5";
    auto characterLevel=bp(219,card0+"plyr_page2_000/plyr_dtl_plt_lv_000/fnt_lv_000");characterLevel.text=L"1";
    for(auto& p:panes)if(p.pointer>=206&&p.pointer<=208)p.alpha=0;
    panes.insert(panes.end(),{playerLevel,characterLevel});briefingReader.Update(BuildScreen(panes));
    require(briefingReader.ReadScreen().find(L"Player level 5. Character level 1")!=std::wstring::npos&&briefingReader.ReadScreen().find(L"Shining Wave")==std::wstring::npos,"Changing Briefing page must replace hidden skills with the visible player and character levels");
    auto wrongOwner=player0;wrongOwner.pointer=220;wrongOwner.owner=12000;wrongOwner.text=L"Unrelated player";panes.push_back(wrongOwner);
    briefingReader.Update(BuildScreen(panes));
    require(briefingReader.ReadScreen().find(wrongOwner.text)==std::wstring::npos,"A duplicate card from another layout cannot be mixed into the current party");
    auto hpDetail=picture(221,"Null_allTL/Null_window_allTL/Null_alfaTL/hp_name_base_01TL/TextBox_hp_attack_name_01TL");hpDetail.owner=13000;hpDetail.text=L"Shining Wave";
    auto hpSentence=picture(222,"Null_allTL/Null_window_allTL/Null_alfaTL/hp_name_base_01TL/TextBox_hp_attack_sentence_01TL");hpSentence.owner=13000;hpSentence.text=L"Emit a pulse of light from afar.";
    panes.insert(panes.end(),{hpDetail,hpSentence});
    auto briefingDetails=BuildScreen(panes);
    require(briefingDetails.modal&&briefingDetails.title==L"Briefing. Details","The Briefing Details overlay must be recognized above its underlying card page");
    briefingReader.Update(briefingDetails);
    require(briefingReader.ReadScreen().find(L"HP Attack Shining Wave. Emit a pulse of light from afar.")!=std::wstring::npos,"Visible skill details must retain their matching attack name and explanation");
    panes[0].alpha=0;
    require(BuildScreen(panes).title!=L"Briefing","A hidden Briefing header cannot identify an inactive screen");
    auto summonHeader=picture(230,"header/hdr_txt");summonHeader.texture="hdr_txt_summon_mine";
    auto summonName=picture(231,"Null_A13_summon_01/Null_info1/info_base/fnt_sumn_name_L");summonName.owner=14000;summonName.texture="fnt_sumn_name_L_odi";
    auto summonDescription=picture(232,"Null_A13_summon_01/Null_info1/info_base/TextBox_summon_info");summonDescription.owner=14000;summonDescription.text=L"Odin's blessing imparts speed equal to his sword swings. Charge Speed: Slow";
    auto before=picture(233,"Null_A13_summon_01/Null_info2/kouka_base_b/TextBox_kouka1_a");before.owner=14000;before.text=L"Greased Lightning";
    auto beforeInfo=picture(234,"Null_A13_summon_01/Null_info2/kouka_base_b/TextBox_kouka1_b");beforeInfo.owner=14000;beforeInfo.text=L"Boosts dash gauge max value by 1.1x.";
    auto after=picture(235,"Null_A13_summon_01/Null_info2/kouka_base_b_02/TextBox_kouka1_a_02");after.owner=14000;after.text=L"Bladeglint";
    auto afterInfo=picture(236,"Null_A13_summon_01/Null_info2/kouka_base_b_02/TextBox_kouka1_b_02");afterInfo.owner=14000;afterInfo.text=L"Boosts move speed by 1.0625x.";
    auto beforeLabel=picture(237,"Null_A13_summon_01/Null_info2/kouka_head_base_01/fnt_head_before");beforeLabel.owner=14000;beforeLabel.texture="fnt_head_before";
    auto afterLabel=picture(238,"Null_A13_summon_01/Null_info2/kouka_head_base_02/fnt_head_after");afterLabel.owner=14000;afterLabel.texture="fnt_head_after";
    panes={summonHeader,summonName,summonDescription,before,beforeInfo,after,afterInfo,beforeLabel,afterLabel,briefingFooter};
    Reader summonReader;auto summon=BuildScreen(panes);
    require(summon.title==L"Ally Summon Selection"&&summonReader.Update(summon)==L"Ally Summon Selection. Odin","The actual selected summon name must be read from its English image texture");
    require(summonReader.ReadScreen().find(L"Pre-Summoning. Greased Lightning. Boosts dash gauge")!=std::wstring::npos&&summonReader.ReadScreen().find(L"Post-Summoning. Bladeglint")!=std::wstring::npos,"Summon effects need their displayed before/after labels rather than unlabelled prose");
    require(summonReader.ReadHelp().find(summonDescription.text)!=std::wstring::npos&&summonReader.ReadHelp().find(L"Pre-Summoning")!=std::wstring::npos,"Summon explanation, charge speed and effects must remain available with F3");
    panes[1].texture="fnt_sumn_name_L_randam";panes[2].text=L"Select a summon at random.";
    for(auto& p:panes)if(p.pointer>=233&&p.pointer<=236)p.alpha=0;
    require(summonReader.Update(BuildScreen(panes))==L"Question marks","The literal question-mark name must follow the current native selection");
    require(summonReader.ReadScreen().find(L"Greased Lightning")==std::wstring::npos,"Hidden effects from the prior summon cannot leak into Random");
    auto otherSummon=summonDescription;otherSummon.owner=15000;otherSummon.pointer=239;otherSummon.text=L"Inactive summon";panes.push_back(otherSummon);
    summonReader.Update(BuildScreen(panes));
    require(summonReader.ReadScreen().find(otherSummon.text)==std::wstring::npos,"A duplicate summon-info layout cannot replace the selected summon's explanation");
    panes[0].texture="hdr_txt_summon_ribal";panes[1].texture="fnt_sumn_name_L_odi";
    auto rivalSummon=BuildScreen(panes);
    require(rivalSummon.title==L"Rival Summon Selection"&&summonReader.Update(rivalSummon)==L"Rival Summon Selection. Odin","The following summon screen must identify Rival Summon Selection and its selected name");
    auto oldAllyHeader=panes[0];oldAllyHeader.pointer=250;oldAllyHeader.texture="hdr_txt_summon_mine";oldAllyHeader.alpha=0;
    panes.push_back(oldAllyHeader);
    require(BuildScreen(panes).title==L"Rival Summon Selection","A transparent prior Ally header cannot replace the Rival title");
    // Combat's prerequisite uses this third header with the same public
    // selected-name/effect panel. PID73972 omitted both Alexander and Odin.
    auto combatSummonPanes=std::vector<NativePane>{summonHeader,summonName,summonDescription,before,beforeInfo,after,afterInfo,beforeLabel,afterLabel};
    combatSummonPanes[0].texture="hdr_txt_summon_sele";
    combatSummonPanes[1].texture="fnt_sumn_name_L_ale";
    Reader combatSummonReader;
    require(combatSummonReader.Update(BuildScreen(combatSummonPanes))==L"Summon Selection. Alexander",
        "Combat's own summon header must identify the menu and announce the displayed selected image name");
    combatSummonPanes[1].texture="fnt_sumn_name_L_odi";
    require(combatSummonReader.Update(BuildScreen(combatSummonPanes))==L"Odin",
        "A changed image name at the same Combat summon pane must announce the new selection");
    auto foreignSummonName=combatSummonPanes[1];foreignSummonName.pointer=251;foreignSummonName.owner=15000;foreignSummonName.lastSeen=200;
    foreignSummonName.texture="fnt_sumn_name_L_ale";combatSummonPanes.push_back(foreignSummonName);
    combatSummonReader.Update(BuildScreen(combatSummonPanes));
    require(combatSummonReader.Repeat()==L"Summon selection unavailable"&&
        combatSummonReader.ReadScreen().find(L"Alexander")==std::wstring::npos&&combatSummonReader.ReadScreen().find(L"Odin")==std::wstring::npos,
        "Two opaque summon name-panel owners cannot establish the current selected summon");
    combatSummonPanes.pop_back();combatSummonPanes[1].texture="unreviewed_summon_image";
    combatSummonReader.Update(BuildScreen(combatSummonPanes));
    require(combatSummonReader.Repeat()==L"Summon name unavailable","An unknown Combat summon image must not retain the prior selected name");
    auto hiddenFallback=picture(240,"unmapped/TextBox");hiddenFallback.text=L"Hidden generic text";hiddenFallback.alpha=0;
    require(BuildScreen({hiddenFallback}).items.empty(),"The generic native-text fallback cannot speak a transparent pane");
    // Results: paired native text, exact English placings and rendered score cells.
    auto rh=picture(300,"header/hdr_txt");rh.texture="hdr_txt_buttle_result";
    auto scoreDigit=[&](std::uintptr_t id,const std::string& path,int digit,const char* texture,std::uintptr_t owner) {
        auto p=picture(id,path.c_str());p.owner=owner;p.texture=texture;p.valueSourceTexture=texture;p.displayedValue=digit;return p;
    };
    const std::string resultDetail="DTL_all/dtl_score_rank_all/",scoreBase=resultDetail+"cnq_line_score/Null_num_dtl_all/num_score_";
    panes={rh,scoreDigit(301,scoreBase+"1",7,"num_y",16000),scoreDigit(302,scoreBase+"10",6,"num_y",16000),scoreDigit(303,scoreBase+"100",1,"num_y",16000)};
    auto grade=picture(304,(resultDetail+"txt_score_rank").c_str());grade.owner=16000;grade.texture="txt_rst_rank_e";panes.push_back(grade);
    const std::string blue="Null_RST_timeup/RST_all/RST_BULE_all/",red="Null_RST_timeup/RST_all/RST_RED_all/";
    auto cue=picture(305,(blue+"fnt_cue_b_lose").c_str());cue.owner=17000;cue.texture="fnt_cue_lose_b";panes.push_back(cue);
    auto rivalCue=picture(306,(red+"fnt_cue_r_win").c_str());rivalCue.owner=17000;rivalCue.texture="fnt_cue_win_r";panes.push_back(rivalCue);
    const auto blueCard=blue+"BLUE_plt_002/",blueBase=blueCard+"plt_rst_my_base_002/";
    auto own=picture(307,(blueBase+"sfnt_name_b_002").c_str());own.owner=17000;own.text=L"Nameless Player";panes.push_back(own);
    auto you=picture(308,(blueBase+"fnt_you_002").c_str());you.owner=17000;you.texture="fnt_you";panes.push_back(you);
    auto place=picture(309,(blueCard+"null_BLUE_rank_456_002/fnt_rank_6th_b_002").c_str());place.owner=17000;place.texture="fnt_rank_6th";panes.push_back(place);
    for(int i=0;i<3;++i)panes.push_back(scoreDigit(310+i,blueBase+"Null_num_my_all_002/num_pts_b_"+std::to_string(i==0?1:i==1?10:100)+"_002",i==0?7:i==1?6:1,"num_w",17000));
    auto value=picture(315,"DTL_all/dtl_all/dtl_001/plt_dtl_001/sfnt_dtl_001");value.owner=16000;value.text=L"40";panes.push_back(value);
    auto heading=value;heading.pointer=316;heading.path+="_head";heading.text=L"Prowess Points";panes.push_back(heading);
    auto plv=picture(317,"DTL_all/dtl_right/plt_dtl_plyr/plt_dtl_plyr_dtl01/sfnt_PLV");plv.owner=16000;plv.text=L"5";panes.push_back(plv);
    auto clv=picture(318,"DTL_all/dtl_right/plt_dtl_chr/plt_dtl_chr_dtl01/sfnt_CLV");clv.owner=16000;clv.text=L"1";panes.push_back(clv);
    auto resultFooter=picture(319,"Null_caption_all/Null_caption_00/TextBox_00");resultFooter.text=L"F Details. Left mouse button Next";panes.push_back(resultFooter);
    Reader resultsReader;auto resultsScreen=BuildScreen(panes);auto resultsSpeech=resultsReader.Update(resultsScreen);
    require(resultsScreen.title==L"Results"&&resultsSpeech.find(L"Your team. Defeated")!=std::wstring::npos&&resultsSpeech.find(L"Rival team. Victorious")!=std::wstring::npos,"Results must announce the actual visible team outcome");
    require(resultsSpeech.find(L"Nameless Player. You. 6th. Score 167")!=std::wstring::npos&&resultsSpeech.find(L"Score 167. Grade E")!=std::wstring::npos,"Rendered scores, the own-player mark and placing must keep their labels");
    require(resultsSpeech.find(L"Prowess Points 40")!=std::wstring::npos&&resultsSpeech.find(L"Player level 5")!=std::wstring::npos&&resultsSpeech.find(L"Character level 1")!=std::wstring::npos,"Result categories and levels must be paired with their own visible values");
    require(resultsReader.ReadHelp().find(L"Next")!=std::wstring::npos,"Results must expose its displayed Next control");
    auto subValue=picture(320,"DTL_all/dtl_all/dtl_001/null_dtl_001_01/sfnt_dtl_001_01");subValue.owner=16000;subValue.text=L"40";panes.push_back(subValue);
    auto subHeading=subValue;subHeading.pointer=321;subHeading.path+="_head";subHeading.text=L"Survivor";panes.push_back(subHeading);
    for(auto& p:panes)if(p.pointer==317||p.pointer==318)p.alpha=0;
    auto detailsResults=BuildScreen(panes);
    require(detailsResults.title==L"Results. Details"&&resultsReader.Update(detailsResults).find(L"Survivor 40")!=std::wstring::npos,"The expanded Results categories must be announced when Details opens");
    require(resultsReader.ReadScreen().find(L"Player level")==std::wstring::npos,"A hidden overview level cannot leak into Results Details");
    auto emptyResultValues=panes;
    for(auto& p:emptyResultValues)if(p.pointer==315||p.pointer==320)p.text=L"^00~CHANGE_COLOR,YELLOW~   ";
    Reader emptyResults;emptyResults.Update(BuildScreen(emptyResultValues));
    require(emptyResults.ReadScreen().find(L"Prowess Points unavailable")!=std::wstring::npos&&
        emptyResults.ReadScreen().find(L"Survivor unavailable")!=std::wstring::npos,"A present but empty Results value must be reported unavailable for both category levels");
    auto otherPoints=value;otherPoints.owner=18000;otherPoints.pointer=322;otherPoints.text=L"999";panes.push_back(otherPoints);
    require(resultsReader.Update(BuildScreen(panes)).empty()&&resultsReader.ReadScreen().find(L"999")==std::wstring::npos,"A duplicate result layout must not replace the actual own-player points");
    panes[2].displayedValue=-1;
    resultsReader.Update(BuildScreen(panes));
    require(resultsReader.ReadScreen().find(L"Score unavailable. Grade E")!=std::wstring::npos,"An undecodable score digit must report unavailable rather than silently fabricate a partial score");
    auto rewardHeader=picture(350,"B07_Reward_02_all/plt_reward_title/fnt_title");rewardHeader.owner=20000;rewardHeader.texture="txt_title_plyicon";
    auto ask=picture(351,"right_reward_title/plt_title_ask/sfnt_title_ask");ask.owner=21000;ask.text=L"Change your current icon?";
    auto rewardYes=picture(352,"right_reward_title/Null_menu_yes/Txt_menu_yes");rewardYes.owner=21000;rewardYes.text=L"Yes";
    auto rewardNo=picture(353,"right_reward_title/Null_menu_no/Txt_menu_no");rewardNo.owner=21000;rewardNo.text=L"No";
    auto noHand=picture(354,"right_reward_title/Null_menu_no/hand_cursor_0001");noHand.owner=21000;noHand.texture="hand_cursor";
    auto rewardName=picture(355,"win_all/sfnt_comment");rewardName.owner=21000;rewardName.text=L"[Warrior of Light (FFI)] [FINAL FANTASY]";
    auto moogle=picture(356,"win_all/chat_mogu/sfnt_mogu_chat");moogle.owner=20000;moogle.text=L"You've procured a player icon, kupo!";
    panes={rewardHeader,ask,rewardYes,rewardNo,noHand,rewardName,moogle,rh};
    Reader rewardReader;auto reward=BuildScreen(panes);auto rewardSpeech=rewardReader.Update(reward);
    require(reward.modal&&reward.title==L"Player Icon Obtained"&&rewardSpeech.find(ask.text)!=std::wstring::npos&&rewardSpeech.find(rewardName.text)!=std::wstring::npos,"The reward dialog must identify the obtained item and its actual blocking question above Results");
    require(rewardSpeech.find(L"Yes. No. Selected No")!=std::wstring::npos&&rewardReader.Repeat()==L"No","Reward selection must come from the hand on its own Yes or No row");
    panes[4].alpha=0;rewardReader.Update(BuildScreen(panes));
    require(rewardReader.Repeat()==L"No","A blinking reward hand cannot lose the still-displayed selection");
    auto continueTitle=picture(370,"Null_continue/Null_title/txt_title");continueTitle.owner=22000;continueTitle.texture="txt_title";
    auto rematch=picture(371,"Null_continue/Null_cousor/Null_cousor_00/TextBox_cousor_00");rematch.owner=22000;rematch.text=L"Rematch";
    auto adjust=picture(372,"Null_continue/Null_cousor/Null_cousor_01/TextBox_cousor_01");adjust.owner=22000;adjust.text=L"Adjust Sparring Match Settings";
    auto returnMode=picture(373,"Null_continue/Null_cousor/Null_cousor_02/TextBox_cousor_02");returnMode.owner=22000;returnMode.text=L"Return to Mode Selection";
    auto continueHand=picture(374,"Null_continue/Null_cousor/Null_cousor_01/hand_cursor_01");continueHand.owner=22000;continueHand.texture="hand_cursor";
    auto continueInfo=picture(375,"Null_continue/Null_inf/TextBox_inf");continueInfo.owner=22000;continueInfo.text=L"Return to the sparring match settings screen.";
    Reader continueReader;auto continuing=BuildScreen({continueTitle,rematch,adjust,returnMode,continueHand,continueInfo,resultFooter});
    auto continueSpeech=continueReader.Update(continuing);
    require(continuing.title==L"Continue"&&continuing.modal&&continueSpeech.find(L"Selected Adjust Sparring Match Settings")!=std::wstring::npos,"The post-match Continue panel must expose its actual rows and selected native hand");
    require(continueReader.ReadHelp().find(continueInfo.text)!=std::wstring::npos&&continueReader.ReadScreen().find(returnMode.text)!=std::wstring::npos,"The Continue explanation and return route must remain readable");
    {
    // Combat uses the Continue layout with a different, reviewed Pause title.
    // Its native state8/menu row must win over the battle drawn underneath.
    auto pauseTitle=picture(14000,"Null_continue/Null_title/txt_title");pauseTitle.owner=25000;pauseTitle.texture="txt_title_pause";
    std::vector<NativePane> pausePanes={pauseTitle};
    const wchar_t* pauseLabels[]={L"Continue the Tutorial",L"Move List",L"Return to Tutorial Index",L"Return to Mode Selection"};
    for(int i=0;i<4;++i) {
        const auto suffix=std::string("0")+std::to_string(i);
        auto row=picture(14001+i,("Null_continue/Null_cousor/Null_cousor_"+suffix+"/TextBox_cousor_"+suffix).c_str());
        row.owner=25000;row.text=pauseLabels[i];pausePanes.push_back(row);
    }
    auto pauseHelp=picture(14005,"Null_continue/Null_inf/TextBox_inf");pauseHelp.owner=25000;pauseHelp.text=L"Resume the tutorial.";pausePanes.push_back(pauseHelp);
    for(auto& p:pausePanes){p.tutorialKind=0;p.tutorialOwner=26000;p.tutorialState=8;p.tutorialPauseOwner=25000;p.tutorialPauseRow=0;p.tutorialPauseCount=4;p.tutorialPauseReady=true;}
    auto pauseHp=picture(14006,"Null_ALL/my_base_02/Null_num_hp/num_hp_4");pauseHp.owner=27000;pauseHp.texture="num_hp_b";pauseHp.valueSourceTexture=pauseHp.texture;pauseHp.displayedValue=0;
    require(BuildScreen({pauseHp}).title==L"Battle","Pause's underlay fixture must identify the actual battle HUD");
    pausePanes.push_back(pauseHp);
    Reader pauseReader;auto paused=BuildScreen(pausePanes);const auto pauseSpeech=pauseReader.Update(paused);
    require(paused.title==L"Pause"&&paused.modal&&pauseSpeech.find(L"Continue the Tutorial")!=std::wstring::npos&&pauseReader.Repeat()==L"Continue the Tutorial",
        "A Combat pause must identify the visible Pause title and current native selection above the HUD");
    require(pauseReader.ReadScreen().find(L"Return to Mode Selection")!=std::wstring::npos&&pauseReader.ReadScreen().find(L"HP ")==std::wstring::npos&&pauseReader.ReadHelp()==L"Resume the tutorial.",
        "Pause must expose its displayed exit routes and current help without background HUD speech");
    {
        auto sparring=pausePanes;
        for(auto& p:sparring)if(p.owner==25000){
            p.tutorialOwner=0;
            p.tutorialPauseOwner=0;
            p.normalPauseMode=28000;
            p.normalPauseCount=4;
            p.normalPauseRow=1;
        }
        Reader sparringReader;
        sparringReader.Update(BuildScreen(sparring));
        require(sparringReader.Repeat()==L"Move List",
            "The separately owned CPauseMode must read its current normal battle selection");
        require(sparringReader.ReadScreen().find(L"Return to Mode Selection")!=std::wstring::npos,
            "Normal battle Pause must read the other displayed choices");
        sparring[2].normalPauseMode=28100;
        sparringReader.Update(BuildScreen(sparring));
        require(sparringReader.Repeat()==L"Pause selection unavailable",
            "A row from a different CPauseMode instance cannot be selected");
        sparring[0].normalPauseRow=-1;
        sparringReader.Update(BuildScreen(sparring));
        require(sparringReader.ReadScreen()==L"Pause. Pause selection unavailable",
            "A noninteractive CPauseMode must quarantine stale rows and the battle");
    }
    auto fadingPause=pausePanes;for(auto& p:fadingPause)if(p.tutorialPauseOwner)p.alpha=12;
    Reader pauseEntry;
    require(pauseEntry.Observe(BuildScreen(fadingPause),0).empty()&&pauseEntry.Observe(BuildScreen(fadingPause),330).empty(),
        "The observed pause opening fade cannot interrupt speech with a temporary unavailable selection");
    require(pauseEntry.Observe(BuildScreen(pausePanes),550).empty(),"Pause entry must wait for the complete opaque menu");
    const auto settledPause=pauseEntry.Observe(BuildScreen(pausePanes),1200);
    require(settledPause.find(L"Continue the Tutorial")!=std::wstring::npos&&settledPause.find(L"selection unavailable")==std::wstring::npos,
        "The settled pause entry must announce the actual choices without the opening fade warning");
    auto lostPause=pausePanes;for(auto& p:lostPause)if(p.tutorialPauseOwner)p.tutorialPauseReady=false;
    pauseEntry.Observe(BuildScreen(lostPause),1300);
    require(pauseEntry.Observe(BuildScreen(lostPause),1500).find(L"Pause selection unavailable")!=std::wstring::npos,
        "Entry settling cannot suppress a persistent unavailable pause after evidence is lost");
    for(const auto* texture:{"", "unrecognized_pause_title", "txt_title"}) {
        auto unreadableTitle=pausePanes;unreadableTitle[0].texture=texture;
        Reader unreadableReader;unreadableReader.Update(BuildScreen(unreadableTitle));
        require(unreadableReader.ReadScreen()==L"Pause. Pause selection unavailable",
            "A positively linked pause with an unreadable title must quarantine rows, help and the battle underneath");
    }
    auto missingPauseTitle=pausePanes;missingPauseTitle.erase(missingPauseTitle.begin());
    Reader missingPauseReader;missingPauseReader.Update(BuildScreen(missingPauseTitle));
    require(missingPauseReader.ReadScreen()==L"Pause. Pause selection unavailable",
        "Visible native pause rows must retain quarantine when the title picture is missing");
    for(auto& p:missingPauseTitle)if(p.tutorialPauseOwner){p.tutorialPauseReady=false;p.tutorialPauseRow=-1;p.tutorialPauseCount=-1;}
    missingPauseReader.Update(BuildScreen(missingPauseTitle));
    require(missingPauseReader.ReadScreen()==L"Pause. Pause selection unavailable",
        "Expired row receipts must retain the positive pause identity without disclosing retained text");
    for(auto& p:missingPauseTitle)if(p.tutorialPauseOwner)p.tutorialState=0x15;
    missingPauseReader.Update(BuildScreen(missingPauseTitle));
    require(missingPauseReader.ReadScreen()==L"Pause. Pause selection unavailable",
        "A still-drawn closing pause with a missing title must remain above the HUD");
    for(auto& p:missingPauseTitle){p.tutorialPauseOwner=0;p.tutorialOwner=0;p.tutorialState=-1;}
    require(BuildScreen(missingPauseTitle).title==L"Battle",
        "Continue-layout text without a native pause identity cannot establish a Pause screen");
    for(auto& p:missingPauseTitle)if(p.owner==25000){p.tutorialPauseOwner=25000;p.tutorialOwner=26000;p.tutorialState=8;p.alpha=0;}
    require(BuildScreen(missingPauseTitle).title==L"Battle",
        "Hidden pause panes cannot mask the active battle even with a retained native identity");
    for(auto& p:pausePanes)if(p.tutorialPauseOwner)p.tutorialPauseRow=1;
    pausePanes[5].text=L"View the move list for your current character.";
    require(pauseReader.Update(BuildScreen(pausePanes)).find(L"Move List")!=std::wstring::npos&&pauseReader.Repeat()==L"Move List",
        "Changing the pause native row must announce the new selection without a blinking hand");
    pausePanes[5].tutorialPauseRow=0;pauseReader.Update(BuildScreen(pausePanes));
    require(pauseReader.ReadHelp().find(L"View the move list")==std::wstring::npos&&pauseReader.ReadHelp().find(L"unavailable")!=std::wstring::npos,
        "Help from the previous pause row cannot accompany the current selection");
    pausePanes[5].tutorialPauseRow=1;
    auto foreignPause=pausePanes[2];foreignPause.owner=28000;foreignPause.lastSeen=200;foreignPause.text=L"Foreign pause row";pausePanes.push_back(foreignPause);
    pauseReader.Update(BuildScreen(pausePanes));
    require(pauseReader.ReadScreen().find(L"Foreign pause row")==std::wstring::npos,"A foreign pause owner cannot replace current row text");
    pausePanes.pop_back();
    auto expiredPause=pausePanes;for(auto& p:expiredPause)if(p.tutorialPauseOwner){p.tutorialPauseReady=false;p.tutorialPauseRow=-1;p.tutorialPauseCount=-1;}
    pauseReader.Update(BuildScreen(expiredPause));
    require(pauseReader.ReadScreen()==L"Pause. Pause selection unavailable","Expired pause receipts must quarantine old rows, help and the HUD");
    for(auto& p:expiredPause){p.tutorialOwner=0;p.tutorialState=-1;p.tutorialPauseOwner=0;}
    pauseReader.Update(BuildScreen(expiredPause));
    require(pauseReader.ReadScreen()==L"Pause. Pause selection unavailable","The rendered Pause title must preserve quarantine after complete receipt loss");
    for(auto& p:pausePanes)if(p.tutorialPauseOwner){p.tutorialPauseCount=6;}
    pauseReader.Update(BuildScreen(pausePanes));
    require(pauseReader.ReadScreen()==L"Pause. Pause selection unavailable","A malformed native pause count cannot expose old rows");
    for(auto& p:pausePanes)if(p.tutorialPauseOwner){p.tutorialPauseCount=4;p.tutorialState=0x15;p.tutorialPauseReady=false;}
    pauseReader.Update(BuildScreen(pausePanes));
    require(pauseReader.ReadScreen()==L"Pause. Pause selection unavailable","A still-drawn closing pause must not fall through to the HUD or retained menu text");
    for(auto& p:pausePanes)if(p.tutorialPauseOwner){p.tutorialState=8;p.tutorialPauseReady=true;}
    auto otherPause=pausePanes[0];otherPause.owner=29000;otherPause.tutorialPauseOwner=29000;otherPause.lastSeen=200;pausePanes.push_back(otherPause);
    pauseReader.Update(BuildScreen(pausePanes));
    require(pauseReader.ReadScreen()==L"Pause. Pause selection unavailable","Two opaque Pause owners cannot establish the foreground panel by recency");
    pausePanes.pop_back();
    auto pauseOverlayBody=picture(14009,"Null_window_all/TextBox_sentence");pauseOverlayBody.owner=31000;pauseOverlayBody.text=L"Unverified instruction";
    auto pauseOverlayTitle=picture(14010,"Null_window_all/TextBox_misson_title");pauseOverlayTitle.owner=31000;
    auto pauseOverlayPage=picture(14011,"Null_window_all/TextBox_slash/TextBox_elements");pauseOverlayPage.owner=31000;
    auto pauseOverlayCount=picture(14012,"Null_window_all/TextBox_slash/TextBox_denominator");pauseOverlayCount.owner=31000;
    auto pauseUnderInstruction=pausePanes;pauseUnderInstruction.insert(pauseUnderInstruction.end(),{pauseOverlayBody,pauseOverlayTitle,pauseOverlayPage,pauseOverlayCount});
    pauseReader.Update(BuildScreen(pauseUnderInstruction));
    require(pauseReader.ReadScreen()==L"Tutorial. Tutorial page unavailable","An unlinked C03 instruction window must quarantine pause rows and HUD underneath it");
    auto pauseDialog=picture(14008,"all/win_01_3line/TextBox_3line");pauseDialog.owner=30000;pauseDialog.text=L"Return to mode selection?";pauseDialog.textPane=true;pauseDialog.opaqueAncestors=true;pausePanes.push_back(pauseDialog);
    auto pauseReceipt=dialogReceipt;pauseReceipt.pointer=29900;pauseReceipt.owner=30000;pauseReceipt.body=14008;
    pauseReceipt.kind=1;pauseReceipt.phase=3;pauseReceipt.bodyLength=24;
    require(BuildScreen(pausePanes,{},pauseReceipt).title==L"Message","A blocking dialog must retain priority over Combat pause");
    }
    // Only the fixed own HUD and fixed clock belong in the battle overview.
    const std::string hpBase="Null_ALL/my_base_02/Null_num_hp/num_hp_",clockBase="Null_Battle_00/Null_time/Null_number/clock_normal/clock_num_nml_";
    panes={};
    for(int i=0;i<4;++i)panes.push_back(scoreDigit(400+i,hpBase+std::to_string(i+4),i==2?7:i==3?3:0,"num_hp_b",23000));
    panes.push_back(scoreDigit(404,"Null_ALL/Null_num_brv/num_brv_w",5,"common_num_brv_w",23000));
    panes.push_back(scoreDigit(405,"Null_ALL/Null_num_brv10/num_brv_w10",2,"common_num_brv_w",23000));
    panes.push_back(scoreDigit(406,"Null_ALL/Null_num_brv100/num_brv_w100",8,"common_num_brv_w",23000));
    panes.push_back(scoreDigit(407,clockBase+"01",0,"clock_num_normal_01",24000));
    panes.push_back(scoreDigit(408,clockBase+"02",4,"clock_num_normal_01",24000));
    panes.push_back(scoreDigit(409,clockBase+"03",2,"clock_num_normal_01",24000));
    auto worldName=picture(410,"Null_B01_Battle_54/Null_gauge_icon_000/gauge_base/TextBox_userid_RED");worldName.owner=25000;worldName.text=L"Unverified world opponent";panes.push_back(worldName);
    Reader hudReader;auto hud=BuildScreen(panes);auto hudSpeech=hudReader.Update(hud);
    require(hud.title==L"Battle"&&hudSpeech.find(L"HP 3700. Bravery 825. Time remaining 2 minutes 40 seconds")!=std::wstring::npos,"The fixed battle HUD must assemble the actual rendered HP, bravery and clock digits with labels");
    require(hudReader.ReadScreen().find(worldName.text)==std::wstring::npos,"Unverified world-name panes cannot leak into the fixed battle HUD");
    auto practiceClock=picture(417,"Null_Battle_00/Null_time/clock_mugen");practiceClock.owner=24000;practiceClock.texture="clock_mugen";
    Reader unlimitedClock;unlimitedClock.Update(BuildScreen({panes[0],practiceClock}));
    require(unlimitedClock.ReadScreen().find(L"No time limit")!=std::wstring::npos,
        "The actual displayed practice infinity clock must expose its no-time-limit meaning");
    practiceClock.texture="unverified_clock";unlimitedClock.Update(BuildScreen({panes[0],practiceClock}));
    require(unlimitedClock.ReadScreen().find(L"No time limit")==std::wstring::npos,
        "An unverified clock image cannot inherit the infinity meaning from its pane path");
    practiceClock.texture="clock_mugen";practiceClock.path="foreign/Null_Battle_00/Null_time/clock_mugen";
    unlimitedClock.Update(BuildScreen({panes[0],practiceClock}));
    require(unlimitedClock.ReadScreen().find(L"No time limit")==std::wstring::npos,
        "A lookalike infinity pane outside the fixed HUD cannot set the clock");
    panes[4].displayedValue=0;panes[5].alpha=0;panes[6].alpha=0;
    require(hudReader.Update(BuildScreen(panes)).empty()&&hudReader.ReadScreen().find(L"Bravery 0")!=std::wstring::npos,"Hidden leading digits must not turn zero bravery into a stale prior value or interrupt ongoing speech");
    panes[1].displayedValue=-1;
    hudReader.Update(BuildScreen(panes));
    require(hudReader.ReadScreen().find(L"HP unavailable")!=std::wstring::npos,"An unverified HP cell cannot become an invented number");
    auto blueStock=picture(411,"Null_Battle_00/life_gauge_frame/tp_gauge_02/life_gauge_blue");blueStock.owner=24000;blueStock.texture="tp_gauge_mask";blueStock.valueSourceTexture=blueStock.texture;blueStock.displayedValue=3;blueStock.stockFormat=0;
    auto redStock=picture(412,"Null_Battle_00/life_gauge_frame/life_gauge_base_r/life_gauge_red");redStock.owner=24000;redStock.texture="tp_gauge_mask";redStock.valueSourceTexture=redStock.texture;redStock.displayedValue=2;redStock.stockFormat=0;
    auto blueSummon=picture(413,"Null_Battle_00/Null_summon_ALL_b/icon_summon_b");blueSummon.owner=24000;blueSummon.texture="icon_summon_odi";blueSummon.valueSourceTexture=blueSummon.texture;blueSummon.displayedValue=40;blueSummon.summonState=1;
    auto redSummon=picture(414,"Null_Battle_00/Null_summon_ALL_r/icon_summon_r");redSummon.owner=24000;redSummon.texture="icon_summon_odi";redSummon.valueSourceTexture=redSummon.texture;redSummon.displayedValue=100;redSummon.summonState=4;
    auto exSkill=picture(415,"Null_ALL/Null_skill_ALL/Null_my_skill_l/icon_skill_ex_00");exSkill.owner=23000;exSkill.texture="icon_exskill_one100_00";exSkill.skillId=1003;exSkill.skillState=0;exSkill.skillPercent=70;
    auto commonSkill=picture(416,"Null_ALL/Null_skill_ALL/Null_my_skill_s/icon_skill_ex_00_000");commonSkill.owner=23000;commonSkill.texture="icon_cmnskill_02";commonSkill.skillId=1;commonSkill.skillState=3;
    panes.insert(panes.end(),{blueStock,redStock,blueSummon,redSummon,exSkill,commonSkill});
    Reader gauges;gauges.Update(BuildScreen(panes));auto gaugeText=gauges.ReadScreen();
    require(gaugeText.find(L"Your team stocks 3")!=std::wstring::npos&&gaugeText.find(L"Enemy team stocks 2")!=std::wstring::npos,"Stock speech must use the displayed blue/red bars, rather than assume team zero is the player team");
    require(gaugeText.find(L"Your summon. Odin. Gauge 40 percent")!=std::wstring::npos&&gaugeText.find(L"Enemy summon. Odin. Ready")!=std::wstring::npos,"Summon speech must pair the visible icon with its own displayed gauge and full animation");
    require(gaugeText.find(L"EX skill. Holy Chain. Charging")!=std::wstring::npos&&gaugeText.find(L"Holy Chain. Recharge 70 percent")!=std::wstring::npos&&gaugeText.find(L"EX skill 1. Mighty Strikes. Ready")!=std::wstring::npos,"Skill speech must use the displayed slot id and HUD animation state");
    panes[panes.size()-2].skillPercent=71;
    require(gauges.Update(BuildScreen(panes)).empty()&&gauges.ReadScreen().find(L"Recharge 71 percent")!=std::wstring::npos,"Continuous recharge must stay current without interrupting speech every percent");
    panes[panes.size()-2].skillState=2;
    require(gauges.Update(BuildScreen(panes)).find(L"Holy Chain. Ready")!=std::wstring::npos,"A newly displayed ready animation must announce skill readiness");
    panes[panes.size()-2].skillId=1;
    gauges.Update(BuildScreen(panes));
    require(gauges.ReadScreen().find(L"EX skill. Name unavailable")!=std::wstring::npos,"A stale id paired with another skill icon must not invent a name");
    panes[panes.size()-2].skillId=1004;panes[panes.size()-2].texture="icon_exskill_fot100_00";
    gauges.Update(BuildScreen(panes));
    panes[panes.size()-2].skillId=1053;panes[panes.size()-2].texture="icon_exskill_fot100_01";panes[panes.size()-2].skillState=6;
    require(gauges.Update(BuildScreen(panes)).find(L"Foul. Ready")!=std::wstring::npos&&gauges.ReadScreen().find(L"Aetherial Pulse")==std::wstring::npos,"A ready follow-up icon must announce its own name, rather than the equipped base skill");
    panes[panes.size()-3].summonState=6;
    gauges.Update(BuildScreen(panes));
    require(gauges.ReadScreen().find(L"Enemy summon. Odin. Gauge resetting")!=std::wstring::npos,"Reset animations must not report the previous full gauge as still ready");
    panes[panes.size()-6].stockFormat=1;panes[panes.size()-5].stockFormat=1;
    panes[panes.size()-6].opaqueAncestors=panes[panes.size()-5].opaqueAncestors=true;
    gauges.Update(BuildScreen(panes));
    require(gauges.ReadScreen().find(L"Your core health unavailable")!=std::wstring::npos&&gauges.ReadScreen().find(L"Enemy core health unavailable")!=std::wstring::npos&&gauges.ReadScreen().find(L"team stocks")==std::wstring::npos,
        "Core format must identify missing Core health without reusing cached stock counts");
    auto& blueCore=panes[panes.size()-6];auto& redCore=panes[panes.size()-5];
    blueCore.opaqueAncestors=redCore.opaqueAncestors=true;blueCore.coreHealthPercent=100;redCore.coreHealthPercent=50;
    Reader coreGauges;const auto coreGaugeEntry=coreGauges.Update(BuildScreen(panes));
    require(coreGaugeEntry.find(L"Your core health about 100 percent")!=std::wstring::npos&&coreGaugeEntry.find(L"Enemy core health about 50 percent")!=std::wstring::npos,
        "Battle entry must announce each actual blue/red Core fill with its side");
    require(coreGauges.Repeat().find(L"Enemy core health about 50 percent")!=std::wstring::npos&&coreGauges.ReadScreen().find(L"Your core health about 100 percent")!=std::wstring::npos,
        "Repeat and Read Screen must retain both current Core bar values");
    Reader settledCore;
    require(settledCore.Observe(BuildScreen(panes),0).empty()&&!settledCore.Observe(BuildScreen(panes),200).empty(),"Core HUD entry must use normal reader settling");
    redCore.coreHealthPercent=49;settledCore.Observe(BuildScreen(panes),300);
    redCore.coreHealthPercent=48;
    require(settledCore.Observe(BuildScreen(panes),350).empty()&&settledCore.Repeat().find(L"Enemy core health about 48 percent")!=std::wstring::npos,
        "Rapid Core changes must stay current in commands while automatic speech coalesces");
    require(settledCore.Observe(BuildScreen(panes),520).find(L"Enemy core health about 48 percent")!=std::wstring::npos&&settledCore.Observe(BuildScreen(panes),720).empty(),
        "A settled Core damage change must announce once");
    redCore.coreHealthPercent=0;coreGauges.Update(BuildScreen(panes));
    require(coreGauges.ReadScreen().find(L"Enemy core health about 0 percent")!=std::wstring::npos,"An empty Core bar must remain readable");
    const auto coreBaseline=panes;
    for(int variant=0;variant<7;++variant) {
        auto rejected=coreBaseline;auto& bar=rejected[rejected.size()-6];
        if(variant==0)bar.coreHealthPercent=-1;
        if(variant==1)bar.coreHealthPercent=101;
        if(variant==2)bar.valueSourceTexture="old_core_texture";
        if(variant==3)bar.texture="unreviewed_core_texture";
        if(variant==4)bar.alpha=254;
        if(variant==5)bar.opaqueAncestors=false;
        if(variant==6)bar.owner=25000;
        coreGauges.Update(BuildScreen(rejected));
        require(coreGauges.ReadScreen().find(L"Your core health about")==std::wstring::npos&&coreGauges.Repeat().find(L"Your core health about")==std::wstring::npos,
            "An invalid, foreign, replaced or faded Core receipt cannot retain a percentage in commands");
        if(variant<6)require(coreGauges.ReadScreen().find(L"Your core health unavailable")!=std::wstring::npos&&coreGauges.Repeat().find(L"Your core health unavailable")!=std::wstring::npos,"A currently visible faded or unverified Core bar must retain its side-labelled unavailable item in commands");
    }
    auto fadedCore=coreBaseline;fadedCore[fadedCore.size()-6].alpha=254;
    Reader fadedCoreReader;fadedCoreReader.Observe(BuildScreen(coreBaseline),0);fadedCoreReader.Observe(BuildScreen(coreBaseline),200);
    fadedCoreReader.Observe(BuildScreen(fadedCore),300);
    require(fadedCoreReader.Observe(BuildScreen(fadedCore),500).find(L"Your core health unavailable")!=std::wstring::npos,
        "A settled visible Core fade must automatically retain the unavailable side label");
    fadedCore[fadedCore.size()-6].alpha=0;fadedCoreReader.Update(BuildScreen(fadedCore));
    require(fadedCoreReader.ReadScreen().find(L"Your core health")==std::wstring::npos,"A genuinely hidden Core bar must remain suppressed");
    auto newerReplacement=coreBaseline;auto replacement=blueCore;replacement.pointer=417;replacement.lastSeen=200;replacement.coreHealthPercent=-1;
    newerReplacement.push_back(replacement);coreGauges.Update(BuildScreen(newerReplacement));
    require(coreGauges.ReadScreen().find(L"Your core health unavailable")!=std::wstring::npos&&coreGauges.ReadScreen().find(L"Your core health about")==std::wstring::npos,
        "A newer unverified bar cannot borrow an older same-path percentage");
    auto ordinaryStocks=coreBaseline;
    ordinaryStocks[ordinaryStocks.size()-6].stockFormat=0;ordinaryStocks[ordinaryStocks.size()-5].stockFormat=0;
    coreGauges.Update(BuildScreen(ordinaryStocks));
    require(coreGauges.ReadScreen().find(L"Your team stocks 3")!=std::wstring::npos&&coreGauges.ReadScreen().find(L"Enemy team stocks 2")!=std::wstring::npos&&coreGauges.ReadScreen().find(L"core health")==std::wstring::npos,
        "Returning to ordinary battles must preserve stock counts and exclude retained Core percentages");
    auto coreInstructions=combatSlide;
    for(auto& p:coreInstructions)if(p.tutorialWindowOwner){p.alpha=255;p.tutorialState=6;p.tutorialWindowState=2;p.tutorialPage=0;p.tutorialPageCount=5;p.tutorialPageReady=true;}
    coreInstructions.insert(coreInstructions.end(),coreBaseline.begin(),coreBaseline.end());
    coreGauges.Update(BuildScreen(coreInstructions));
    require(BuildScreen(coreInstructions).modal&&coreGauges.ReadScreen().find(L"core health")==std::wstring::npos,
        "A native instruction overlay must retain priority over Core health");
    auto corePause=coreBaseline;auto corePauseTitle=picture(530,"Null_continue/Null_title/txt_title");
    corePauseTitle.owner=540;corePauseTitle.texture="txt_title_pause";corePauseTitle.tutorialKind=0;corePauseTitle.tutorialOwner=550;
    corePauseTitle.tutorialState=8;corePauseTitle.tutorialPauseOwner=540;corePauseTitle.tutorialPauseRow=0;corePauseTitle.tutorialPauseCount=4;corePauseTitle.tutorialPauseReady=true;
    corePause.push_back(corePauseTitle);coreGauges.Update(BuildScreen(corePause));
    require(BuildScreen(corePause).modal&&coreGauges.ReadScreen().find(L"core health")==std::wstring::npos,"A native Pause overlay must retain priority over Core health");
    NativeDialogReceipt coreDialog;coreDialog.pointer=510;coreDialog.owner=520;coreDialog.state=2;coreDialog.kind=2;coreDialog.phase=8;coreDialog.epoch=1;coreDialog.submitted=true;coreDialog.fresh=false;coreDialog.missingBodyBuilds=2;
    coreGauges.Update(BuildScreen(coreBaseline,{},coreDialog));
    require(coreGauges.ReadScreen()==L"Message. Message text unavailable","A positively submitted unavailable native dialog must still mask the Core HUD");
    {
    const std::string objectiveBase="Null_mission_text/Null_mission_01/";
    auto objective=picture(16000,(objectiveBase+"misson_base_01/TextBox_misson_01").c_str());
    objective.textPane=true;objective.owner=31000;objective.text=L"Move to the destination.";
    objective.tutorialKind=0;objective.tutorialOwner=32000;objective.tutorialState=6;
    objective.tutorialObjectiveOwner=31000;objective.tutorialObjectiveHead=33000;objective.tutorialObjectiveEpoch=1;
    objective.tutorialObjectiveRow=0;objective.tutorialObjectiveState=1;objective.tutorialObjectiveRole=1;objective.tutorialObjectiveReady=true;
    auto practiceHp=scoreDigit(16001,"Null_ALL/my_base_02/Null_num_hp/num_hp_4",0,"num_hp_b",34000);
    require(BuildScreen({practiceHp}).title==L"Battle","Practice's underlay must be the real battle HUD");
    Reader practice;const auto practiceSpeech=practice.Update(BuildScreen({objective,practiceHp}));
    require(practiceSpeech.find(L"Objective 1. Move to the destination.")!=std::wstring::npos,
        "The current displayed practice objective must be announced with the battle HUD");
    require(practice.ReadHelp().find(objective.text)!=std::wstring::npos&&practice.Update(BuildScreen({objective,practiceHp})).empty(),
        "Practice help must retain the current objective without repeating it every frame");
    practiceHp.displayedValue=1;
    require(practice.Update(BuildScreen({objective,practiceHp}))==L"HP 1","A changed own HP value must speak without retriggering objective speech");
    auto changedObjective=objective;changedObjective.text=L"Jump to the destination.";
    require(practice.Update(BuildScreen({changedObjective,practiceHp})).find(changedObjective.text)!=std::wstring::npos,
        "A newly displayed objective must be announced without waiting for a new Battle screen");
    changedObjective.tutorialObjectiveEpoch=2;
    require(practice.Update(BuildScreen({changedObjective,practiceHp})).find(changedObjective.text)!=std::wstring::npos,
        "Reopening a lesson must announce its identical objective with the new native generation");
    require(BuildScreen({objective}).title==L"Objectives","An objective must remain readable if the fixed HP pane is absent");
    auto cleared=objective;cleared.pointer=16002;cleared.path=objectiveBase+"misson_base_01/TextBox_misson_clear_01";
    cleared.tutorialObjectiveRole=2;cleared.tutorialObjectiveState=3;
    cleared.alpha=153;
    Reader dimmedObjective;dimmedObjective.Update(BuildScreen({cleared,practiceHp}));
    require(dimmedObjective.ReadScreen().find(L"Objective 1. Move to the destination.")!=std::wstring::npos,
        "The actual completed instruction remains sighted-readable at its intentional alpha 153");
    for(const auto opacity:{152,154,255}) {
        auto fadingCleared=cleared;fadingCleared.alpha=static_cast<std::uint8_t>(opacity);
        dimmedObjective.Update(BuildScreen({fadingCleared,practiceHp}));
        require(dimmedObjective.ReadScreen().find(cleared.text)==std::wstring::npos,
            "Other completed-text opacities cannot masquerade as the intentional dimmed leaf");
    }
    auto dimmedActive=objective;dimmedActive.alpha=153;
    dimmedObjective.Update(BuildScreen({dimmedActive,practiceHp}));
    require(dimmedObjective.ReadScreen().find(objective.text)==std::wstring::npos,
        "The completed-text exception must not relax an active instruction's opacity");
    auto litGem=cleared;litGem.pointer=16009;litGem.textPane=false;litGem.text.clear();
    litGem.path=objectiveBase+"icon_gem_01/icon_check_gem_eff_01";
    litGem.texture="misson_check_gem_eff";litGem.tutorialObjectiveRole=5;litGem.alpha=255;
    dimmedObjective.Update(BuildScreen({cleared,litGem,practiceHp}));
    require(dimmedObjective.ReadScreen().find(L"Objective 1. Move to the destination. Cleared")!=std::wstring::npos,
        "The persistent visible completion glow must retain completion after the CLEARED word disappears");
    for(int variant=0;variant<7;++variant) {
        auto rejectedGem=litGem;
        if(variant==0)rejectedGem.alpha=254;
        if(variant==1)rejectedGem.texture="misson_check_gem";
        if(variant==2)rejectedGem.tutorialObjectiveEpoch=2;
        if(variant==3){rejectedGem.owner=35000;rejectedGem.tutorialObjectiveOwner=35000;}
        if(variant==4)rejectedGem.tutorialObjectiveReady=false;
        if(variant==5)rejectedGem.tutorialObjectiveState=1;
        if(variant==6)rejectedGem.path="foreign/"+litGem.path;
        dimmedObjective.Update(BuildScreen({cleared,rejectedGem,practiceHp}));
        require(dimmedObjective.ReadScreen().find(L". Cleared")==std::wstring::npos,
            "Fading, grey, stale, foreign, expired, active or malformed completion glow cannot complete a row");
    }
    auto duplicateGem=litGem;duplicateGem.pointer=16010;
    dimmedObjective.Update(BuildScreen({cleared,litGem,duplicateGem,practiceHp}));
    require(dimmedObjective.ReadScreen().find(L". Cleared")==std::wstring::npos,
        "Two completion-glow receipts cannot establish one current row mark");
    auto secondCleared=cleared;secondCleared.pointer=16011;secondCleared.tutorialObjectiveRow=1;
    secondCleared.path="Null_mission_text/Null_mission_02/misson_base_02/TextBox_misson_clear_02";
    secondCleared.text=L"Move to the next destination.";
    auto secondGem=litGem;secondGem.pointer=16012;secondGem.tutorialObjectiveRow=1;
    secondGem.path="Null_mission_text/Null_mission_02/icon_gem_02/icon_check_gem_eff__02";
    dimmedObjective.Update(BuildScreen({cleared,litGem,secondCleared,secondGem,practiceHp}));
    require(dimmedObjective.ReadScreen().find(L"Objective 2. Move to the next destination. Cleared")!=std::wstring::npos,
        "Row two's actual double-underscore completion-glow path must retain its completed instruction");
    secondGem.path="Null_mission_text/Null_mission_02/icon_gem_02/icon_check_gem_eff_02";
    dimmedObjective.Update(BuildScreen({secondCleared,secondGem,practiceHp}));
    require(dimmedObjective.ReadScreen().find(L". Cleared")==std::wstring::npos,
        "An invented regular spelling must not stand in for row two's actual completion pane");
    auto clearMark=cleared;clearMark.pointer=16003;clearMark.path=objectiveBase+"txt_clear_01/txt_misson_clear_01";
    clearMark.alpha=255;
    clearMark.textPane=false;clearMark.text.clear();clearMark.texture="txt_misson_clear";clearMark.tutorialObjectiveRole=3;
    Reader completed;completed.Update(BuildScreen({cleared,clearMark,practiceHp}));
    require(completed.ReadScreen().find(L"Objective 1. Move to the destination. Cleared")!=std::wstring::npos,
        "A current cleared-text pane and visible reviewed CLEARED image must expose completion");
    clearMark.tutorialObjectiveEpoch=2;completed.Update(BuildScreen({cleared,clearMark,practiceHp}));
    require(completed.ReadScreen().find(L". Cleared")==std::wstring::npos&&completed.ReadScreen().find(L"Completion mark unavailable")!=std::wstring::npos,
        "A completion mark from a different lesson generation cannot complete the current row");
    clearMark.tutorialObjectiveEpoch=1;clearMark.alpha=0;completed.Update(BuildScreen({cleared,clearMark,practiceHp}));
    require(completed.ReadScreen().find(L". Cleared")==std::wstring::npos,"Hidden completion artwork cannot be announced from a native flag alone");
    clearMark.alpha=255;clearMark.tutorialObjectiveState=1;
    completed.Update(BuildScreen({objective,clearMark,practiceHp}));
    require(completed.ReadScreen().find(L". Cleared")==std::wstring::npos,"CLEARED artwork cannot override an active objective's current row state");
    auto allComplete=clearMark;allComplete.pointer=16004;allComplete.path="Null_mission_text/Null_mission_allclear/txt_misson_allclear";
    allComplete.texture="txt_misson_allclear";allComplete.tutorialObjectiveRole=4;allComplete.tutorialObjectiveRow=-1;
    allComplete.tutorialObjectivesComplete=true;allComplete.tutorialCompletionEpoch=1;
    completed.Update(BuildScreen({cleared,allComplete,practiceHp}));
    require(completed.ReadScreen().find(L"Objectives complete")!=std::wstring::npos,"Visible COMPLETE artwork must accompany the current native all-complete flag");
    allComplete.tutorialObjectivesComplete=false;completed.Update(BuildScreen({cleared,allComplete,practiceHp}));
    require(completed.ReadScreen().find(L"Objectives complete")==std::wstring::npos,"An old COMPLETE image cannot announce a false completion");
    allComplete.tutorialObjectivesComplete=true;auto secondComplete=allComplete;secondComplete.pointer=16007;
    completed.Update(BuildScreen({cleared,allComplete,secondComplete,practiceHp}));
    require(completed.ReadScreen().find(L"Objectives complete")==std::wstring::npos,
        "Two simultaneous completion images cannot establish one current completion mark");
    auto closingComplete=allComplete;closingComplete.tutorialObjectiveReady=false;closingComplete.tutorialCompletionReady=true;
    closingComplete.tutorialCompletionEpoch=1;
    auto closingGoal=cleared;closingGoal.tutorialObjectiveReady=false;
    Reader finalCompletion;finalCompletion.Update(BuildScreen({closingGoal,closingComplete,practiceHp}));
    require(finalCompletion.ReadScreen().find(L"Objectives complete")!=std::wstring::npos&&
        finalCompletion.ReadScreen().find(L"Objective unavailable")==std::wstring::npos&&
        finalCompletion.ReadScreen().find(closingGoal.text)==std::wstring::npos,
        "The drawn COMPLETE message must survive the battle's transition without reviving expired active-goal text");
    closingComplete.tutorialState=0x14;finalCompletion.Update(BuildScreen({closingComplete,practiceHp}));
    require(finalCompletion.ReadScreen().find(L"Objectives complete")!=std::wstring::npos,
        "A current COMPLETE image can remain drawn while Tutorial returns to its index");
    auto invalidCompletion=closingComplete;invalidCompletion.tutorialObjectiveEpoch=0;
    finalCompletion.Update(BuildScreen({invalidCompletion,practiceHp}));
    require(finalCompletion.ReadScreen().find(L"Objectives complete")==std::wstring::npos,"Missing completion generation cannot retain COMPLETE");
    invalidCompletion=closingComplete;invalidCompletion.tutorialCompletionEpoch=0;
    finalCompletion.Update(BuildScreen({invalidCompletion,practiceHp}));
    require(finalCompletion.ReadScreen().find(L"Objectives complete")==std::wstring::npos,"A reset all-complete flag must expire its separate generation");
    invalidCompletion=closingComplete;invalidCompletion.tutorialCompletionReady=false;
    finalCompletion.Update(BuildScreen({invalidCompletion,practiceHp}));
    require(finalCompletion.ReadScreen().find(L"Objectives complete")==std::wstring::npos,"An expired completion receipt cannot name retained artwork");
    invalidCompletion=closingComplete;invalidCompletion.tutorialState=8;
    finalCompletion.Update(BuildScreen({invalidCompletion,practiceHp}));
    require(finalCompletion.ReadScreen().find(L"Objectives complete")==std::wstring::npos,"A paused lesson cannot use the battle-end completion exception");
    invalidCompletion=closingComplete;invalidCompletion.alpha=153;
    finalCompletion.Update(BuildScreen({invalidCompletion,practiceHp}));
    require(finalCompletion.ReadScreen().find(L"Objectives complete")==std::wstring::npos,"COMPLETE artwork must remain opaque through the transition");
    invalidCompletion=closingComplete;invalidCompletion.texture="unreviewed_complete";
    finalCompletion.Update(BuildScreen({invalidCompletion,practiceHp}));
    require(finalCompletion.ReadScreen().find(L"Objectives complete")==std::wstring::npos,"An unknown completion texture cannot be named from native flags");
    invalidCompletion=closingComplete;invalidCompletion.pointer=16009;
    finalCompletion.Update(BuildScreen({closingComplete,invalidCompletion,practiceHp}));
    require(finalCompletion.ReadScreen().find(L"Objectives complete")==std::wstring::npos,"Duplicate battle-end completion artwork is ambiguous");
    auto activeEpochComplete=allComplete;activeEpochComplete.tutorialObjectiveEpoch=7;activeEpochComplete.tutorialCompletionEpoch=2;
    activeEpochComplete.tutorialCompletionReady=true;
    auto activeEpochBody=cleared;activeEpochBody.tutorialObjectiveEpoch=7;
    Reader gateChangeReader;gateChangeReader.Update(BuildScreen({activeEpochBody,activeEpochComplete,practiceHp}));
    activeEpochComplete.tutorialObjectiveReady=false;activeEpochBody.tutorialObjectiveReady=false;
    require(gateChangeReader.Update(BuildScreen({activeEpochBody,activeEpochComplete,practiceHp})).empty(),
        "An unchanged COMPLETE occurrence must not repeat when active-goal gates close and its counters differ");
    auto completeBanner=picture(16020,"txt_tutorialclear/txt_tutorial_tutorialclear1");
    completeBanner.owner=36000;completeBanner.texture="txt_tutorial_tutorialclear";
    completeBanner.tutorialKind=0;completeBanner.tutorialOwner=32000;completeBanner.tutorialState=6;
    completeBanner.tutorialBannerOwner=36000;completeBanner.tutorialBannerControl=36100;
    completeBanner.tutorialBannerEpoch=1;completeBanner.tutorialBannerState=1;completeBanner.tutorialBannerReady=true;
    Reader announcementReader;announcementReader.Update(BuildScreen({closingGoal,completeBanner,practiceHp}));
    require(announcementReader.ReadScreen()==L"Tutorial complete",
        "The actual TUTORIAL COMPLETE announcement must replace expired goal and background HUD speech");
    auto simultaneousComplete=closingComplete;simultaneousComplete.tutorialState=6;
    announcementReader.Update(BuildScreen({closingGoal,simultaneousComplete,completeBanner,practiceHp}));
    require(announcementReader.ReadScreen()==L"Tutorial complete. Objectives complete"&&
        announcementReader.ReadHelp().find(L"Objectives complete")!=std::wstring::npos,
        "Simultaneous validated COMPLETE and TUTORIAL COMPLETE images must both remain readable without retained goals or HUD");
    auto fadingCombinedBanner=completeBanner;fadingCombinedBanner.alpha=153;fadingCombinedBanner.tutorialBannerReady=false;
    announcementReader.Update(BuildScreen({closingGoal,simultaneousComplete,fadingCombinedBanner,practiceHp}));
    require(announcementReader.ReadScreen()==L"Objectives complete",
        "A validated smaller COMPLETE remains available while the larger banner is fading in");
    Reader fadingCompletionReader;
    require(fadingCompletionReader.Update(BuildScreen({simultaneousComplete,fadingCombinedBanner,practiceHp}))==L"Objectives complete",
        "The already opaque COMPLETE must announce while the larger banner fades in");
    require(fadingCompletionReader.Update(BuildScreen({simultaneousComplete,completeBanner,practiceHp}))==L"Tutorial complete",
        "The newly opaque banner must announce without repeating the unchanged COMPLETE occurrence");
    require(fadingCompletionReader.ReadScreen()==L"Tutorial complete. Objectives complete"&&
        fadingCompletionReader.ReadHelp()==L"Tutorial complete. Objectives complete",
        "Delta announcement must preserve both visible completion messages for screen and help commands");
    auto foreignParentComplete=simultaneousComplete;foreignParentComplete.tutorialOwner=99999;
    announcementReader.Update(BuildScreen({foreignParentComplete,completeBanner,practiceHp}));
    require(announcementReader.ReadScreen()==L"Tutorial complete",
        "A completion from another Tutorial parent cannot be joined to the current banner");
    auto duplicateCombinedComplete=simultaneousComplete;duplicateCombinedComplete.pointer=16022;
    announcementReader.Update(BuildScreen({simultaneousComplete,duplicateCombinedComplete,completeBanner,practiceHp}));
    require(announcementReader.ReadScreen()==L"Tutorial complete",
        "Duplicate smaller completion images must not gain acceptance through the banner composition");
    announcementReader.Update(BuildScreen({completeBanner}));
    require(announcementReader.Update(BuildScreen({completeBanner})).empty(),"An unchanged banner must not repeat each draw");
    auto reopenedBanner=completeBanner;reopenedBanner.tutorialBannerEpoch=2;
    require(announcementReader.Update(BuildScreen({reopenedBanner}))==L"Tutorial complete",
        "A new native banner occurrence at reused pane addresses must speak again");
    auto badBanner=completeBanner;badBanner.tutorialBannerReady=false;
    announcementReader.Update(BuildScreen({badBanner,practiceHp}));
    require(announcementReader.ReadScreen()==L"Announcement unavailable","Lost banner readiness must quarantine its retained artwork and underlay");
    badBanner=completeBanner;badBanner.tutorialBannerOwner=37000;
    announcementReader.Update(BuildScreen({badBanner,practiceHp}));
    require(announcementReader.ReadScreen()==L"Announcement unavailable","A foreign banner owner cannot grant completion speech");
    badBanner=completeBanner;badBanner.tutorialBannerEpoch=0;
    announcementReader.Update(BuildScreen({badBanner,practiceHp}));
    require(announcementReader.ReadScreen()==L"Announcement unavailable","An occurrence-less banner cannot retain a previous completion");
    badBanner=completeBanner;badBanner.texture="unreviewed_banner";
    announcementReader.Update(BuildScreen({badBanner,practiceHp}));
    require(announcementReader.ReadScreen()==L"Announcement unavailable","An unknown image cannot inherit TUTORIAL COMPLETE from its path");
    badBanner=completeBanner;badBanner.alpha=153;
    require(BuildScreen({badBanner,practiceHp}).items.empty()&&BuildScreen({badBanner,practiceHp}).title.empty(),
        "A fading announcement must quietly quarantine the HUD without inheriting the dim-text exception");
    for(int state:{0,3}) {
        badBanner=completeBanner;badBanner.tutorialBannerState=state;
        announcementReader.Update(BuildScreen({badBanner,practiceHp}));
        require(announcementReader.ReadScreen().find(L"Tutorial complete")==std::wstring::npos,
            "Idle and closing announcement copies must never speak completion");
    }
    badBanner=completeBanner;badBanner.path="txt_tutorialclear/txt_tutorial_tutorialclear_out";
    announcementReader.Update(BuildScreen({badBanner,practiceHp}));
    require(announcementReader.ReadScreen().find(L"Tutorial complete")==std::wstring::npos,
        "An outgoing effect that reuses the art is not the primary announcement");
    badBanner=completeBanner;badBanner.pointer=16021;
    announcementReader.Update(BuildScreen({completeBanner,badBanner,practiceHp}));
    require(announcementReader.ReadScreen()==L"Announcement unavailable","Two drawn primary banners cannot establish one current announcement");
    auto beginBanner=completeBanner;beginBanner.path="txt_missonstart/txt_tutorial_missonstart";beginBanner.texture="txt_tutorial_missionstart";
    announcementReader.Update(BuildScreen({beginBanner,practiceHp}));
    require(announcementReader.ReadScreen()==L"Begin","The proved English BEGIN image must keep its exact misson/mission path and texture spellings");
    auto failedBanner=completeBanner;failedBanner.path="txt_failed/txt_tutorial_failed";failedBanner.texture="txt_tutorial_failed";
    announcementReader.Update(BuildScreen({failedBanner,practiceHp}));
    require(announcementReader.ReadScreen()==L"Failed","The reviewed primary FAILED artwork must expose a failed lesson");
    auto staleObjective=objective;staleObjective.tutorialObjectiveReady=false;
    Reader stalePractice;stalePractice.Update(BuildScreen({staleObjective,practiceHp}));
    require(stalePractice.ReadScreen().find(objective.text)==std::wstring::npos&&stalePractice.ReadScreen().find(L"Objective unavailable")!=std::wstring::npos,
        "Expired objective receipts must report unavailable and withhold retained goal text");
    staleObjective.tutorialObjectiveOwner=0;staleObjective.tutorialObjectiveHead=0;staleObjective.tutorialObjectiveEpoch=0;
    stalePractice.Update(BuildScreen({staleObjective,practiceHp}));
    require(stalePractice.ReadScreen().find(objective.text)==std::wstring::npos&&stalePractice.ReadScreen().find(L"Objective unavailable")!=std::wstring::npos,
        "Exact visible objective structure must quarantine text after complete receipt loss");
    auto otherObjective=objective;otherObjective.owner=35000;otherObjective.tutorialObjectiveOwner=35000;otherObjective.pointer=16005;otherObjective.lastSeen=500;
    otherObjective.text=L"Foreign objective";stalePractice.Update(BuildScreen({objective,otherObjective,practiceHp}));
    require(stalePractice.ReadScreen().find(objective.text)==std::wstring::npos&&stalePractice.ReadScreen().find(otherObjective.text)==std::wstring::npos,
        "Two visible objective owners cannot establish current text by recency");
    auto malformedObjective=objective;malformedObjective.tutorialObjectiveRow=3;
    stalePractice.Update(BuildScreen({malformedObjective,practiceHp}));
    require(stalePractice.ReadScreen().find(objective.text)==std::wstring::npos,"Out-of-range objective rows cannot disclose text");
    malformedObjective=objective;malformedObjective.tutorialObjectiveState=5;
    stalePractice.Update(BuildScreen({malformedObjective,practiceHp}));
    require(stalePractice.ReadScreen().find(objective.text)==std::wstring::npos,"A retained visible pane cannot override the native hidden-row state");
    malformedObjective=objective;malformedObjective.owner=0;malformedObjective.root=0;malformedObjective.tutorialObjectiveOwner=0;
    stalePractice.Update(BuildScreen({malformedObjective,practiceHp}));
    require(stalePractice.ReadScreen().find(objective.text)==std::wstring::npos,"A missing native objective owner cannot disclose retained goal text");
    malformedObjective=objective;malformedObjective.tutorialState=8;
    stalePractice.Update(BuildScreen({malformedObjective,practiceHp}));
    require(stalePractice.ReadScreen().find(objective.text)==std::wstring::npos,"Paused practice cannot disclose a retained objective through stale ready fields");
    auto thirdObjective=objective;thirdObjective.pointer=16008;thirdObjective.tutorialObjectiveRow=2;
    thirdObjective.path="Null_mission_text/Null_mission_03/misson_base_03/TextBox_misson_03";thirdObjective.text=L"Move the camera.";
    stalePractice.Update(BuildScreen({objective,thirdObjective,practiceHp}));
    require(stalePractice.ReadScreen().find(L"Objective 3. Move the camera.")!=std::wstring::npos,
        "The third actual objective row must remain readable in display order");
    objective.alpha=0;stalePractice.Update(BuildScreen({objective,practiceHp}));
    require(stalePractice.ReadScreen().find(L"Objective")==std::wstring::npos,"A wholly hidden objective cannot mask an ordinary battle");
    objective.alpha=255;
    auto objectiveDialog=picture(16006,"all/win_01_3line/TextBox_3line");objectiveDialog.owner=36000;objectiveDialog.text=L"Return to tutorial index?";objectiveDialog.textPane=true;objectiveDialog.opaqueAncestors=true;
    auto objectiveReceipt=dialogReceipt;objectiveReceipt.pointer=35900;objectiveReceipt.owner=36000;objectiveReceipt.body=16006;
    objectiveReceipt.kind=1;objectiveReceipt.phase=3;objectiveReceipt.bodyLength=25;
    require(BuildScreen({objective,practiceHp,objectiveDialog},{},objectiveReceipt).title==L"Message","A blocking dialog must retain priority over practice objectives");
    require(BuildScreen({simultaneousComplete,completeBanner,practiceHp,objectiveDialog},{},objectiveReceipt).title==L"Message",
        "A blocking dialog must retain priority over both simultaneous completion images");
    }
    auto missionHeader=picture(440,"header/hdr_txt");missionHeader.texture="hdr_txt_mission_sele";
    const std::string mission="Null_mission_all/Null_mission/win_mission_list/";
    auto missionChapter=picture(441,(mission+"Null_mssion_title/txt_title").c_str());missionChapter.owner=23000;missionChapter.texture="txt_title_000_move";
    // Live 107C90 state 3 selects the A-G category list using S+28C.
    // Confirm enters state 4, whose separate body controller uses S+37C.
    missionChapter.missionFocus=3;missionChapter.missionCategory=0;missionChapter.missionRow=0;missionChapter.missionCategoryOwner=24000;
    auto moving=picture(442,"Null_customize_menu/Null_menu_0000/Txt_menu_0000");moving.owner=24000;moving.text=L"A. Moving";
    auto targeting=picture(443,"Null_customize_menu/Null_menu_0001/Txt_menu_0001");targeting.owner=24000;targeting.text=L"B. Targeting";
    auto movingHand=picture(444,"Null_customize_menu/Null_menu_0000/hand_cursor_0000");movingHand.owner=24000;movingHand.texture="hand_cursor";
    auto condition=picture(445,(mission+"Null_list_ALL/btn_choice_01/TextBox_mission_01").c_str());condition.owner=23000;condition.text=L"Perform a free dash while grounded (x3).";
    auto conditionNumber=picture(446,(mission+"Null_list_ALL/btn_choice_01/TextBox_nom_mission_01").c_str());conditionNumber.owner=23000;conditionNumber.text=L"1";
    auto progress=picture(447,(mission+"Null_list_ALL/btn_choice_01/TextBox_progress_01").c_str());progress.owner=23000;progress.text=L"6/8";
    auto completion=picture(448,(mission+"Null_mssion_title/Null_comp/TextBox_reward_comp").c_str());completion.owner=23000;completion.text=L"Unknown Lands (Original)";
    auto rewardGil=picture(449,(mission+"Null_clr_reward/base_txt_clrrwrd/TextBox_reward_clear").c_str());rewardGil.owner=23000;rewardGil.text=L"300 gil";
    auto instruction=picture(450,(mission+"base_info_list/TextBox_mission_info").c_str());instruction.owner=23000;instruction.text=L"Free dash (grounded): While on the ground, press Shift + WASD.";
    auto missionFooter=picture(451,"Null_caption_all/Null_caption_01/TextBox_01");missionFooter.text=L"Left mouse button Confirm Right mouse button Return R Hide";
    auto behindMode=picture(452,"Null_ALL/Null_anime/txt_mode_dummy");behindMode.texture="txt_mode_01";
    panes={missionHeader,missionChapter,moving,targeting,movingHand,condition,conditionNumber,progress,completion,rewardGil,instruction,missionFooter,behindMode};
    Reader missions;auto missionScreen=BuildScreen(panes);auto missionSpeech=missions.Update(missionScreen);
    require(missions.Repeat()==L"A. Moving","Native Missions state 3 must focus the visible category, rather than a condition with the same index");
    require(missionScreen.modal&&missionSpeech.find(L"Missions. A. Moving")!=std::wstring::npos&&missionSpeech.find(L"Online Modes")==std::wstring::npos,"Missions must take priority over the mode carousel drawn beneath it");
    require(missionSpeech.find(L"Progress 6/8")!=std::wstring::npos&&missionSpeech.find(L"Completion Reward. Unknown Lands (Original)")!=std::wstring::npos&&missionSpeech.find(L"Reward. 300 gil")!=std::wstring::npos,"Missions must pair the displayed condition with progress and both reward sections");
    require(missions.ReadHelp().find(L"Shift + WASD")!=std::wstring::npos&&missions.ReadHelp().find(L"Return")!=std::wstring::npos,"Missions must expose its actual explanation and exit controls");
    auto checked=picture(453,(mission+"Null_list_ALL/btn_choice_01/icon_clear_01").c_str());checked.owner=23000;checked.texture="icon_clear";panes.push_back(checked);
    auto conditionHand=picture(454,(mission+"Null_list_ALL/btn_choice_01/cursor_choice_01/Null_hand_cursor_01/hand_cursor_01").c_str());conditionHand.owner=23000;conditionHand.texture="hand_cursor";panes.push_back(conditionHand);panes[4].alpha=51;panes[1].missionFocus=4;
    missions.Update(BuildScreen(panes));
    require(missions.Repeat().find(condition.text)!=std::wstring::npos&&missions.Repeat().find(L"Complete")!=std::wstring::npos,"The condition hand must take focus over the dimmed category hand and expose the check mark");
    panes.pop_back();require(missions.Update(BuildScreen(panes)).empty()&&missions.Repeat().find(condition.text)!=std::wstring::npos,"An inactive dimmed category hand cannot steal focus during a condition cursor blink");
    panes[7].text=L" ";missions.Update(BuildScreen(panes));require(missions.ReadScreen().find(L"Progress unavailable")!=std::wstring::npos,"An empty mission progress field must explicitly report unavailable");
    {
        CueOptionsMenu volumes;
        CueOptionsKeys keys;
        keys.nextTab=true;
        require(!volumes.Handle(41000,OptionsBoundary::Neither,keys),"interior Options tabs must keep their native controls");
        require(volumes.Handle(41000,OptionsBoundary::Last,keys),"Next on the last tab must open Accessibility");
        keys={};keys.down=true;
        require(volumes.Handle(41000,OptionsBoundary::Last,keys),"Accessibility must own row navigation");
        keys={};keys.right=true;
        volumes.Handle(41000,OptionsBoundary::Last,keys);
        auto view=volumes.TakeFrame();
        require(view.row==1&&view.changes.size()==1&&view.changes[0].row==1&&view.changes[0].amount==5,
            "Right must change only the selected wall-run volume");
        Reader cues;
        cues.Update(CueOptionsScreen(view,{45,65}));
        require(cues.Repeat()==L"Wall-Run Cue Volume. 65 percent","Repeat must read the selected slider and its current value");
        require(cues.ReadScreen().find(L"Target Beacon Volume. 45 percent")!=std::wstring::npos,
            "The other slider must remain independently available in the screen reading");
        keys={};keys.previousTab=true;
        require(volumes.Handle(41000,OptionsBoundary::Last,keys)&&!volumes.Owner(),
            "Previous must close Accessibility back to Language");
        require(volumes.Handle(41000,OptionsBoundary::First,keys),"Previous on Display must also enter Accessibility");
        require(!volumes.Handle(41000,OptionsBoundary::First,keys)&&!volumes.Owner(),
            "Previous again must give normal tab wrapping back to the game");
        keys={};keys.nextTab=true;keys.back=true;
        require(!volumes.Handle(41000,OptionsBoundary::Last,keys),"Back must take precedence over opening Accessibility");
    }
    {
        auto header=picture(51000,"header/hdr_txt");
        header.texture="hdr_txt_rushbtl_coursesele";header.context=53000;
        auto label=picture(51001,"Null_txt_course_ALL/Null_txt_course_0/txt_course_dummy_0_0");
        label.owner=52000;label.context=53000;label.texture="txt_course_nor";label.alpha=242;
        auto cursor=picture(51002,"Null_cursor/pic_cursor");
        cursor.owner=52000;cursor.context=53000;cursor.texture="pic_even_cursor";cursor.alpha=52;
        auto centre=picture(51003,"Null_ODD/Null_center_odd/Null_center_pic_1/pic_dummy_1");
        centre.owner=52000;centre.context=53000;centre.texture="pic_odd_nor";
        auto desc=picture(51004,"Null_ODD/Null_center_odd/fnt_course_mes_1");
        desc.owner=52000;desc.context=53000;desc.text=L"Set the rules and start a trial consisting of six battles with AI players.";
        Reader trial;
        trial.Update(BuildScreen({header,label,cursor,centre,desc}));
        require(trial.Repeat()==L"Basic"&&trial.ReadHelp()==desc.text,
            "A Gauntlet trial must speak the printed name and its current explanation");
        centre.texture="pic_odd_bos";
        trial.Update(BuildScreen({header,label,cursor,centre,desc}));
        require(trial.Repeat()==L"Trial selection unavailable"&&trial.ReadHelp().empty(),
            "An old course name and help must not become the selection of a newly drawn course");
    }
    std::cout<<"Native screen mapping checks passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
