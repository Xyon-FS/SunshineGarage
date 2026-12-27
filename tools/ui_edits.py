"""Build the SunshineGarage FBE1 edits using only phonekit and Sunshine UI code.

The digests identify the unmodified screen and the expected result of each edit
on the supported game build. The original screen is not part of this source.
"""
import argparse
from pathlib import Path

from phonekit import edits, framework, rbftree, ui
from phonekit.game import set_bool
from sunshine369 import cover_art

S, V = ui.S, ui.V
TEXTURES = {
    "Sun": "audio_mix_joh_01",
    "Word0": "vehicle_weapon_minigun_off", "Word1": "vehicle_weapon_rocket_off",
    "Word2": "vehicle_weapon_lmg", "Word3": "vehicle_underglow",
}
BASE_SHA256 = "9e3793e10280d8e73d2bb1ace66069b401c6bc8da0433ab1e1a44e6410025514"
# Ordered by list length (1..16), then zero-based row.
RESULT_SHA256 = (
    'af7ad038f4204a0d977cde417af073b1ee9354e8f2b359168175faeeb0543bdd',
    'af7ad038f4204a0d977cde417af073b1ee9354e8f2b359168175faeeb0543bdd',
    'ae1826254ac5b099de51926213818ea5548f31e0cf0cbe813b8911a3961c3274',
    'af7ad038f4204a0d977cde417af073b1ee9354e8f2b359168175faeeb0543bdd',
    '3840b792a708a6735ec86b3cfe981b6750097e8b41bc9dda77eeb61dd26a602e',
    '50993336a26f6eb3237ae42d690ec7b9f448f15a3a4c1cd2f2c06448e987dba5',
    'af7ad038f4204a0d977cde417af073b1ee9354e8f2b359168175faeeb0543bdd',
    '5e98ae9e76de9054cbd05099fb73d970fc6459323119768887a51e2a8c2cc9b1',
    'e9ef30116f52059e90dfb69df2510f021d847b56491bf4f368c9aa8bf59eeae2',
    'df9e89dc0187035092bc27cdb860a6f4523d61bc1e30681b6d2c11ee6d353516',
    'af7ad038f4204a0d977cde417af073b1ee9354e8f2b359168175faeeb0543bdd',
    '77b19c136e43a240b18cdf9966ca31b609486988df6e0178d37929e1c245a03a',
    '758549902fd6ae64b48be850c337c9e6fa55c1553e3e84ca6dbcb6f1bba95c32',
    '6433228a6038f7cf7beb4b4e23d51e523f5739571a667e55b7d612f02cce3eb9',
    '52c03e61f292eb71e28e7762bff2273b9a42a82cae37ee6a87d8bae4c50678bf',
    'af7ad038f4204a0d977cde417af073b1ee9354e8f2b359168175faeeb0543bdd',
    '5077246853178c17111fd633f221191d8d8af079242f705ce12904b0ea88ef8d',
    'dce3b751804b621751b1f4341dd9d38e00f54fc9857db8a8207d4fe413c19551',
    '737fb1301e4ae8f3584f8fb1f5b2f7da629c591cb8361b1130cb399f3e67b61a',
    'd96db7e909b73139809c5ae13b1d6a1b8c91ed29577fc43f939209196bd175a5',
    '151e6b1957ae3589e7722b5332bf8c257562a8e4bd7fc246d3fb2a43f368aad6',
    'af7ad038f4204a0d977cde417af073b1ee9354e8f2b359168175faeeb0543bdd',
    '54bc570ee0bec4a755ef24c7f14249ffe2210c4aa7f3a864d67b7021200ea068',
    'db58055ca846aeef66684266ebc6d135bbdaeb1fa2de71e1ee5402734cc24e12',
    '6fb11e53931b2493b6cbe1c7a6152241ce011f4e31ad876acfa927e924ae95e8',
    '6200369f0e4ddad4524b3cdbbf0392e94bd27fe77b440fe39e6f28f30e704b79',
    '4254c5b38de7fefb82cdfabca555ca08dc0023987bea12cde9073aa23c40b850',
    'fcdeaa5fd0c7b16fae001267d6b3a85c7a2a561d81497651f799cce2cdddaade',
    'af7ad038f4204a0d977cde417af073b1ee9354e8f2b359168175faeeb0543bdd',
    '8cb7a1a608211e31c4e8564d7b0df98518f070c1f0a94edfb7e8964671fb8ed0',
    '6fbcd1ee2454c88eed1d4d067e426580b6a7160f498a60374d453db2f9b7ee8b',
    'ce8623790cf380054ec0e4368ce8abcec8986755bafcf625a830c26abc1d3e69',
    'de4c66345e1e16cc2b03a219fa61c7cdaec86ead5481a3237cd66592b821f582',
    'e6e112d0add43f462c8a0e6748614100b5c9702b1100a9fd11b32936471e7608',
    '0c610d240466aa585b64e96c7ed58e7c4bfd99074b88a145fdf74d81d2a80110',
    'aba9214fec0be6c06be4b001a19fb954e0b85a1d2dc199489d86afd900e54fdc',
    'af7ad038f4204a0d977cde417af073b1ee9354e8f2b359168175faeeb0543bdd',
    'bd03735f3ac3ee48fc69a67b055950a1ca61328a804ad15ae4401b7f5896281a',
    '2ae1504fa7f8f7d598738d03c7096e6a17c186ad1f6089e5ff34df7543a54ad2',
    'c1d21c49dee3ccb199c7a6a7bc00317fb422850fd1c79ab8e8b04103be2dd2e9',
    'eaf93065ca3ba09b1785186485e5ba5ee1689396679a5147249bad82a71c6238',
    '79642b8de17f00727c2a85576a272b70fa2d7297cb4b73321e2a79299eb00ff8',
    '251d66adec8fd8c484a33e8bec2773d9bce4906a1415b9a1b3107b4653ab84d4',
    'bc62820c37034e160a0b78a4322eb3f1c0535dd6cda64b5161b2dddba1fd0b83',
    'ea060b6be94fa87e8ccb0374e0f74839d86c82a00d2d143e0b6c67cc73e070ff',
    'af7ad038f4204a0d977cde417af073b1ee9354e8f2b359168175faeeb0543bdd',
    '207a1418c251b5811afd54eabea351c44faa277a7a306bc94ae0e74c9ebf0c77',
    '83ffebaf5c1dcabea2906679adc991172377c029540333bd3a856fb5affecf37',
    '447a91b05cab8bc3c49f9b96f658db67935dc863977f0965925cf5c29c9d5699',
    'ca18d907ddcbdfa2c75b4f5c71b6a56d1f039fce9694fa99e05e13c6603d647b',
    'c4d04d6aef00c50ae4676b494713419b8c376c571fd007d8a7e19c2a3e00dbf6',
    'e87072ca413ecb39df5acb1873c23863cbf8603d7b471b801d550cd6ff70049e',
    '550b15ea4979bc810f38e0f5f42606eebb97e28619bfa1ec0cf10f048e1d7e5a',
    'a4b49b5e1d73ff0ecf4c08b959f42d4d285fd24065bf95fd36552c69251f14c1',
    '6413eca56c55c9427ef4326a7ef879fd79690ad5a839f84ffa9154f4e9ee15a0',
    'af7ad038f4204a0d977cde417af073b1ee9354e8f2b359168175faeeb0543bdd',
    'a0c63d369fda92b4d8263cac3879b198f6cd49eddd31e0aa944681f7273d4a85',
    'bb4a2cd19c76d5221b58199d9e8270827e606047e182d85c9e90f40e863c5fa9',
    '188beb48841f06fe3e15518802730614e67dc73f1fa1083b49860e4bde85b201',
    '1560c51de3af6a3df60d662de22d330a6610814d34b4cce6c235d806c11bbac2',
    '32ac4e3c706740658998306f610af691c833514aeaf1489468ec929a7c1c6d01',
    'bac0b97d0d5fba44a64e994f5d5df5ad49e6d57034a0d5895fa6c8b66b3c1d95',
    'daf07d60244692b7f261987873373681d71eeae4608b15bcceaeaad5a4f98683',
    '9ce513695a50ea02942722a00484ec336863df97a88d1369f2de7a84c9cf9f14',
    '03c0590c652feb7091dfc12a1a678679a20ad0d92f1a265511a7f27f2ae724a9',
    'bacf7695cc6b4242649379fd1078d13deb908ebff71241a6c5c2d5829ace8720',
    'af7ad038f4204a0d977cde417af073b1ee9354e8f2b359168175faeeb0543bdd',
    'c667146857c33799355df9377cdbdff20eec2afb3aba993ea1214c1367d27f5d',
    '20755a2e210653226ad515831db1393dc162ce1a9dd79da980b155d5036f96cc',
    '454e2b39199a1f9839a7481a9a1cd3e7b3ffbb0ad88ba3d16afa06744a114279',
    '19a14629a180e74106246920bd505e848702eaf1a572fb2eb770523879449059',
    'd40aa7727339fcb1702f1f29ccd0d079f589ac403633860f0b01b8b292baa654',
    '5d768b5dd2d384c4b0ffcc71303321260a2078a3d4c5e8b87c389f7f177651ae',
    '05babdd3953adabdcef53adb86de6c1383a305bc6a4fb00136ee421740ddfa93',
    'ab386e01cbf56c1e6142f2aaf25a6c882d1b97fb6da3b8188f2ef1cb7e2657f0',
    'b146c646e74df45d7093e7426deed218f15aa973772e943db8c6fb5db130471c',
    'e923f678e09c2815fb5bbb61ad55e95ecfd8346ec17ca088eaedb0773e37fd92',
    'ebd63120ce948000fe8dc680ea5d89d0ba6e3805312be60442fcdf9293e2d5f9',
    'af7ad038f4204a0d977cde417af073b1ee9354e8f2b359168175faeeb0543bdd',
    'bdf2d4c942707143f6d862076a56aea918d6cb4c83e88bf9e005ebf7d898c76b',
    'd415541f1b47baacf0ed3ce9e38b1d46381eaa07d086664075824275554ffa95',
    'eda664f90eeacfe3cd19943348d2990bf30b93f762972ab887dc4950a7ecd943',
    'e42b739e9bf8ea061ff9e82207d2b150e07084de69a5c86871aab4ffe2cfff5f',
    'e22deb6add16a9f09863da9e62899b4873eeb7851d95be5459fd2cc1c153d06e',
    '93bf33872ff81d740bf6adf0dcf47a17386f21f935e207cb6eed2bbc82dd7a74',
    '950381e84dcd1b8be0aef8b25c7b332daec912052ae785a6392277e6e71861be',
    'ba3c34a914570df9c7f42ccb763083a36dbcb560d8d93c50631edffae40271e6',
    'ba21d8713c512c0ac82af12b2cba439b1813d2936c223901867a03f52a59102c',
    'd10ab8f2cc887e11e55bf3da2a5168edc534b72a1cfd6951977f700495fa0f71',
    '0015e4e95b2724d84a6e3c835765b29469dc180f314eb5de9cab787175fe80a9',
    '1d5e4f1bd06d0ca68655d81508601ad92ea7c65d878af40582983d265f655139',
    'af7ad038f4204a0d977cde417af073b1ee9354e8f2b359168175faeeb0543bdd',
    '923d6cfd1f0a192627052ddb92a865f01639cc70fa0d8f2c92adaeef4b0226ed',
    '5370f9edb0b3610b7fdc720f7f8efb1c6e27902802b9111c7a528e124bdc9851',
    'df65ae8306abea17f8dc7a845f7ec90b4a996d3e03157037ab4c3c834682fead',
    'c725213c0f6b02adca7b65df8f815ef4317eb5ec423c697a413318acb32259fc',
    '2a155045082b1fc1a084b0ea62aa0f39c79b60cfd999de1152f3afdb5ed3618f',
    'a6854aea0a4efd5ce6ec300f24cd935f6fd83ad048b037e901a37291a63d99ab',
    'f521af1313a045763f28e87a3326b9ddfea21c65919c7f9311f5dd4629268422',
    '67d6146dfe47493176c7ca55149a7bbe6b021e07bc36dfbfa2eeb3c81ed9f829',
    '9dbfee056c1893407592e80fab6a03ea2362a598240ceb25e6cbcaed366ca086',
    'b0ec394086e25c123b21c3c5536568cbac6ae59190f39cb056bc27f42ecf72d5',
    '20d698e1abceb5cedd72fd80bd9e7a55320ab7df4d0f9f8be7c49ee07d4e514f',
    '6a2bf4551fef9a948a9e6bec5a22dcc325a5f77aace37ebfc0795cff6453b872',
    'd334d3476f445c8f8b6128dccec6f040b1186a1ba1296bfd23e83ef07542af69',
    'af7ad038f4204a0d977cde417af073b1ee9354e8f2b359168175faeeb0543bdd',
    '97e63b5d9ea488665229f2248420d3cee418b9dfdf2daa790e1a4c6bc8303311',
    '925c76bc8cdb8333c993f3ec534b96deaa8561bcbebd96e82d983d2b660ba864',
    'd71837de938c3128d72f2fb51bff1c620137ac0f257395f40f3e34b3ec5261d9',
    '7523556596de029adc8ede92ba6250989c1f66c182e6953181ee6956c25181c3',
    '8649c5ce56cd1fc134de740f55da2aa6cb53ab8a62b244b64b72e08edc15a07d',
    'f9118aeef29ed4bf559af0161411d477952aea8c596bfc386bc5b4999f778a1f',
    'cb9faa5c1d4761ff74fbac3db2529bffd84c3e942f28eb4c0c86d316fc51b36a',
    'ed3ce395cc48a0e66a6af7f1ac3ae41edf7a4ae42ca5474b7b6729f86f8dfc2f',
    '7dc14af6a438d47be6f102da024740a1e78fc92a70abc2f55f586faa278fe960',
    '7dd42af2e417bd28eb6a5b648f7bdb21b217926014aad5f5f0069ae45004b104',
    'd7664e0f3cc5bfe1edc2e955194561c2c1c2b138c0dfc72fea1d332d115bdeea',
    '2674b3e5cce69f4d411777e24fa2ac0754fcd0ff8beb813f7aebe1503641bc26',
    '3deb1960eef42a5a5e2d36c7992f756054ed935b41c5c788d3ec627f467c000d',
    '27da2618f470cd4611b69f217c6bc14d80c4cdefd69b9ac19b80945815f89578',
    'af7ad038f4204a0d977cde417af073b1ee9354e8f2b359168175faeeb0543bdd',
    'b94237f9476e77f71be704ed9e64c5b80ab5964e4d32b081edc5ff252a25fd41',
    '5312ca2bae1706ee186cc9d047fc4b8dba5bfd873636e03528bceae31b5f4238',
    'f450de9245cc73f6ad21094deef01b18b0ec95a0edb877496748eb2652b9282c',
    '56742abcf55af82a8ea771266b38a9694c64a18c4917da87569cac978ea0531d',
    '322f7ba93a7e9027c8d26b8ca0c50406f47d96496922faadfaaae214c5a88753',
    '49eae1888e404884d87481584575f585bfad07306e1181d73bc806ff4adb755b',
    'dbe6d5d9c8935bb4eb991654a40b7ed007c7980154018af6772ad1aa9a2e69e9',
    '8e752bd921edc65466814a5c86f46347cac5089780257db33fee3b2473ed9a1c',
    '1d062848ba0fb1a53efdd5906a11f2c87db90ec2fa7529929071f7dfbf5c95e1',
    '4f275659b114754626d42fd7ddc736d1de4a0a51fb67e0ad60307cc55c30276e',
    'ca25a0f5e5c57d3f34d9fc8de08bc6304c3b9a64a2d03007e5f00a5d0c72b2e0',
    'cfbd782ad8e16caab021ffdc529187f49d7d8d49b9833c35fe16880c69d67a03',
    '64ac53526e05c23ded0555f088eddc9b24c6bc88bd836c96c67d5a03f7bbd6e5',
    'd098b9c8f8614d3d51a9762f64625cd76086ff8da27c13583ead9eb5ef673724',
    '8e798fc4ec30560bc7ba2a38ca95641fecafc5d14d18f8adb62fa528fda5f1d4',
)


def launcher():
    program = framework.launcher()
    main = program.root.by_id(framework.STATE).by_id("app_sandbox_main")
    main.kid("LinkMap").append(framework.flow_link("mg257_quote", ["mg257_probe"]))

    def event(name, kind, value, path):
        return S("Item", V("ID", name),
                 S("State", rbftree.AS("type", "StateDispatchScriptEvent"),
                   V("Channel", "CELLPHONE"),
                   S("Event", V("Type", kind), V("HashParameter", value))),
                 S("LinkMap", framework.flow_link("next", path)))

    main.append(S("Children",
                  event("mg257_probe", "UISCRIPTEVENTTYPE_NEW_PAGE",
                        "MG257_PROBE", ["^", "mg257_launch"]),
                  event("mg257_launch", "UISCRIPTEVENTTYPE_ITEM_SELECTED",
                        "LaunchFocusedApp", ["^"])))
    return program.bytes()


def tile():
    link = ui.kid(ui.bind_alpha(ui.INT(2), {159: 0}, default=100), "LinkRequests")[3][0]
    program = edits.Prog()
    prefab = program.root.kid("rage__fwuiPrefab").kid("PrefabObject")
    prefab.kid("BindingSet").kid("LinkRequests").append(link)
    return program.bytes()


def masked(name, children, state, slot=2):
    panel = ui.panel(name, children, ui.FILL(), binding=ui.shown_if((ui.INT(slot), state)))
    set_bool(panel, "Visible", False)
    return panel


def waiting():
    return masked("PAN_Check", cover_art(TEXTURES, "Checking vehicle..."), 159)


def transition():
    program = edits.Prog()
    program.root.kid("UIScreen").kid("Children").append(masked("PAN_MG349", [waiting()], 1, slot=1))
    return program.bytes()


def review():
    def line(key, text, y, size, binding=None):
        box = ui.LP(w=784, h=100, ha="HALIGN_CENTER", m=(0, y, 0, 0))
        return ui.label(key, text, lp=box, size=size, halign="CENTER",
                        color="COLOR_PURE_WHITE", fit=True, binding=binding)

    return masked("PAN_Review", [
        ui.rect("RECT_Review", "COLOR_PURE_BLACK"),
        line("TXT_Title", "SUNSHINE", 110, 46),
        line("TXT_Car", " ", 410, 61, ui.bind_text(ui.TEXT(2))),
        line("TXT_Position", " ", 520, 38, ui.bind_text(ui.TEXT(4))),
        line("TXT_Open", "X   Retrieve vehicle", 765, 48),
        line("TXT_Back", "Circle   Cancel", 875, 36),
    ], 165)


def focus(count, row, section='garage'):
    program = edits.Prog()
    panel = ui.panel("PAN_MG165", [waiting(), review()], ui.FILL())
    program.root.kid("UIScreen").kid("Children").append(panel)
    if section == 'personal':
        return program.bytes()  # Native first list, same cover.
    if row == 0:
        # Keep each title with its list. References resolve on the console.
        children = program.root.named("SP_Lists").kid("Children")
        sections = [children.kid("Item", i) for i in range(6)]
        children.drop("Item")
        order = (sections[2:4] + sections[:2] + sections[4:]
                 if section == 'impound' else sections[4:] + sections[:4])
        for section in order:
            children.append(section)
    else:
        impound = section == 'impound'
        stack = program.root.named("STACK_Impounded_Vehicles" if impound else "STACK_Garage_Vehicles")
        stack.beh("navigable").append(S("NavData", V("Flags", ui.TAKE)))
        stack.behaviors().append(ui.set_focus(row)[0])
        binding = ui.bind_map("BehaviorSet.Behaviors.setFocus.FocusIndex",
                              "UiVehicleManagement._impoundedVehiclesList.Count" if impound else "UiVehicleManagement._garageVehiclesList.Count",
                              {n: row for n in range(row+1, 17)} if impound else {count: row}, 63)
        stack.kid("BindingSet").kid("LinkRequests").append(ui.kid(binding, "LinkRequests")[3][0])
    return program.bytes()


def numbers(code):
    return ",".join(map(str, code))



def personal_card():
    # Keep native focus and VEHICLE_CARD intact. Only observe the localised name.
    program = edits.Prog()
    obj = program.root.kid('rage__fwuiPrefab').kid('PrefabObject')
    obj.kid('BehaviorSet').kid('Behaviors').append(ui.ITEM(
        'uiFocusedScriptEventBehavior', V('Name', 'sunshineName'),
        V('EventChannel', 'SUNSHINE_LOCALISED')))
    obj.kid('BindingSet').kid('LinkRequests').append(S('Item',
        S('MemberPath', V('PathType', 'PATH_LOCAL'),
          V('Path', 'BehaviorSet.Behaviors.sunshineName.HashParameter')),
        S('BindingSetup', V('Path', '_vehicleNameLocalisedText')),
        V('LinkAttributes', 'OPTIONAL_LINK')))
    return program.bytes()


def layouts():
    lines = [f'#define MG147_BASE "{BASE_SHA256}"',
             'struct mg_layout { const uint8_t *code; unsigned length; const char *digest; };']
    table = ["static const struct mg_layout layouts[545]={"]
    lines.append(f"static const uint8_t personal_name[] = {{{numbers(personal_card())}}};")
    lines.append('#define PERSONAL_BASE "16d699621963b7269de766f29e106d9619986de8804714e9386b39bdf77ceccd"')
    table.append('[3]={personal_name,sizeof personal_name,"fa47b236d0729231f996069db9739ea74ee23fe75a832386fdf8ae916344cf5a"},')
    for slot, section, digest in (
        (1, 'personal', '0cbba6594ff7d9bdd1abf78ada29c37c9d4933118e3088ccbf993f332a223ce7'),
        (2, 'impound', '4b38f78fb0fc508f83f77e163fb8db4a0454d14fab653142e7c82d9d5d22d88d'),
    ):
        name = f"focus_{slot}"
        lines.append(f"static const uint8_t {name}[] = {{{numbers(focus(1, 0, section))}}};")
        table.append(f'[{slot}]={{{name},sizeof {name},"{digest}"}},')
    for row, digest in enumerate((
        '26ddb1d4301248342c9df2a68e2b353ba8d17a6c7f86e9fa27d4cb31b77c60f8',
        '2cbabf491e573f5864a2b5b6a344da57ad6e12a842b35b811ca20de107492b8a',
        'ec4bccedee0d9418fe56a10503fdcb4c6838219aa7e239f6c38b5bde44f9a1e9',
        '2035fe764682babc120499252c72b619a94927420bb9e7247194bb0527997675',
        '14e4268ba1d883ab3e6bc88ba9fb32ed534edfd2dedcb5014881d53188a88921',
        'c8872b9cc60acfae96564aa42ab46eee79fcd57b546b0aa98a8b6cb75311e4eb',
        '7f8a39bf70317485c15d7a40a485f3aaab102f03639a6e8c24ea09c760214cd2',
        'b9d196f8ed2b02c7a09a89e57f9da610ed5aff5636c21333096a3e64a9818f3e',
        '9feb934f1c90747e6c46d6ecf6af3768fb7415e5e236104e07ef883bb6547ffc',
        '5595b0a4662d5f6c7d5a1d03ab16047c0176ff5dd6859331904931d54413602c',
        '9a7023185fbaa898486eee009956dca502a6bc060228c4dfb6797f89ad5dcf03',
        '5e3a182215f252200cb8a10e76efd556a557a3605215aa522ab8fef3bdf36cb7',
        'e016ab43558c1c00d2bc9024d58e5ac7575110c70cc88ff52cc8b2ef5739254c',
        'cbbee78f12ae37c2ecf5ea3d507e239b7128d43eb5f0069a5d6aa637b33fcdba',
        '805f37271a013a34f3ed5c0a08c28bf373c5b1194097ac2aa2c33123dd1e379c',
    ), 1):
        slot = 529 + row
        name = f"impound_{row}"
        code = focus(0, row, 'impound')
        lines.append(f"static const uint8_t {name}[] = {{{numbers(code)}}};")
        table.append(f'[{slot}]={{{name},sizeof {name},"{digest}"}},')
    slots = ((n, row) for n in range(1, 17) for row in range(n))
    for (count, row), digest in zip(slots, RESULT_SHA256, strict=True):
        slot = count * 32 + row + 1
        name = f"focus_{slot}"
        lines.append(f"static const uint8_t {name}[] = {{{numbers(focus(count, row))}}};")
        table.append(f'[{slot}]={{{name},sizeof {name},"{digest}"}},')
    return "\r\n".join(lines + table + ["};", ""]).encode("ascii")


def build(out):
    out.mkdir(parents=True, exist_ok=True)
    (out / "launcher163.bin").write_bytes(launcher())
    for name, code in (("alpha350", tile()), ("cover349", transition())):
        line = f"static const uint8_t {name}[]={{{numbers(code)}}};\n"
        (out / (name + ".inc")).write_bytes(line.encode("ascii"))
    (out / "layouts147.h").write_bytes(layouts())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    build(parser.parse_args().out)
