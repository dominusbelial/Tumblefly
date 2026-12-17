# SPDX-License-Identifier: GPL-3.0-or-later
"""Convert the UI test's 32-bit SDL software surfaces to RGB PNGs."""
from hashlib import sha256
from pathlib import Path
from struct import pack, unpack_from
from zlib import compress, crc32


def chunk(name, data):
    return pack(">I", len(data)) + name + data + pack(">I", crc32(name + data))


# Match the four display labels in source ID order against the playing guide.
guide = Path("README.md").read_text().split("| Steer tool |")[1].splitlines()[2:]
for row, axes in enumerate(Path("build/stick-map.txt").read_text().splitlines()):
    assert axes in guide[row], (row, axes)


# Uncompressed RGB scanlines (filter 0), Bullseye software SDL for the unified tabs.
normal = {
    "vary-track": "0b753e4a211404c6dfb65c48d6c2b07ec619763b62d7d6ebe80dfa6bab191948",
    "vary-scene": "e54cf65a4a35fdaeab66dcf03a916c4d1af846a458c8cf923f42e795f0feb825",
    "vary-sound": "a95d8e5d2d40b9d39cbea30c095e211fc78faca4561c48823c3defacaf9df1eb",
    "vary-tool": "d0fd3b408e6add0c5d67f7951ff6f7b427f12e1fa9d09b8d81d5b13b46776140",
    "vary-phrase": "559e0ac0775f52a709eff4d8eefd36bd7c5b9ad3ec9fdd5a85b0759fe97cb640",
    "vary-chain": "3ae6e3a957db1e31e462c030435d17ef9bb99816cc0b046c33e8529145e1f1da",
    "vary-share": "8450426d9bf740a3ce2787678cefd6af71ae011e8d751c537758c4ac2a4ab23a",
    "vary-full": "d9bf8d12925f83b0ae4376ad5f6aea89edd9f0715fc9ea0b40497c2fc1ebf3b1",
    "vary-part-help": "e43a9d4a64c6d7b0762bb87fc91e3a92efd562ba5f369599fcca0460c885bebf",
    "small-vary-track": "0ddab9033d8b77974192157ccdd8ee07137772b07ec61e7ba389f8786ef65029",
    "small-vary-scene": "ea751bbae7cce18dea2a40ea60e7f0b322293bff04369e71c1ea103de28677f3",
    "small-vary-sound": "d3e9cf5f2468d0cf62649d4b2492750694670338a02f6e3aefdd4cc590f85fd5",
    "small-vary-tool": "39544f4c27e0e6f7c413ecc6c1db0663cfe848da3265d0273036990621847692",
    "small-vary-phrase": "922af60f4a88e6cf7c47414191cd5bde9bb7323fed468005bf7f25122ec6c601",
    "small-vary-chain": "8f61fb1c9a8421f09cff7ca1e5f694c3addaf08ba446ea37286425b245e835b8",
    "small-vary-share": "4c5b4117c2e641724d42ab057699f066d08b4923acaad2eb8e473f090c99bbcd",
    "small-vary-full": "0b9465d1904d120037e4c41df02f599bd93c0f4f864a823150e77528cfe2472c",
    "small-vary-part-help": "1bd9f7b1a8669c3a31a0e8036ace3f531f7bcefbf21e14caad4a0a42cf9afe35",
    "square-vary-track": "86c7991c315f9d8d17a30391c985fdd9656474c38e4854f4bf816f2dc385cb9a",
    "square-vary-scene": "dff438d551bb17fcc51d03cc8c7386db330277848d2b58ecd74c575764e4ec29",
    "square-vary-sound": "2e6c2e326b13772b4404147120b7c4d236a2316c8fde4e436c3180566b8fbb3e",
    "square-vary-tool": "c43d1a92a417454cac418fbf51e54da2c150be907c8b86d87970152c945dd405",
    "square-vary-phrase": "b936fb2c541524cbda757f07f7eeb9c2ece1a94c324abe48efa53fc15e9ba328",
    "square-vary-chain": "d11fc6244b7c75ba6cc188086297d3226ce3d64363ee9b3712bbdbde1c36fa7b",
    "square-vary-share": "9a490ead1107f377c77d71a58415b2e477d486e27f95e0be65361205c5580c17",
    "square-vary-full": "3e7a40adb446082b6ca46eb3f04353cd93f43456bee37b99bbd9e5203c7122ed",
    "square-vary-part-help": "fbe6156e92a5b512a056c02ed9c33e66f21d4c2557d9c8fb602ca58a94ef68b4",
    "vary-row": "c4ac3dd24b9b74baab6640e6a378f49a43ebfe49a95d1ef5323a61be858a7a78",
    "vary-panel": "41444426841238ca3a657c92369494d0c110466428d83908678362e01ec89007",
    "vary-help": "a26393be7a7be1ad22e27969029de1f4b3820e77dc4276cd652ae0a2c48584fc",
    "vary-seeds": "d6e3bbdfbd60e510420dc3da89a1cb7a6655045b6037953854a9eb3020131aaf",
    "vary-tracks": "6e9a344f43dc4e0de8d61607bf949f5e8dd52e91cb378d93b5799f500b18642a",
    "vary-queued": "981d471518bf8c441cc4740b4356ede5b529153737110695d2f45d572e562293",
    "square-vary-row": "671d6edcb161ff444adb96dd235e6c0221e379f06b0bef6603c73403662aab34",
    "square-vary-panel": "930b000aea5483731cfd55cebd89a9374ef83195ab229be933bfd42f42e7a90e",
    "square-vary-help": "d768a6fce6eb45cc23349e1a3bee25e88eabedccf0f2c4cb0a55126630e6c477",
    "square-vary-seeds": "20a394f74bb20c6b199eeac85285489956f663a5bb2d5dd4c8cc0e7e9968223d",
    "square-vary-tracks": "3082fcd070a2be9060ccb3fa87499738359846af205e2b8fc29ffda438e164ae",
    "square-vary-queued": "fe56802aaeafdc182bb324ae62ffb9cf4ec147024f2f9d437b77a0c82496a1f8",
    "small-vary-row": "8026ab7b52b7136605b6cb0216d72482be71b952f655b67d72c7a6b68bb55ef7",
    "small-vary-panel": "ec1f7642e9857c4ee8bf6a819aecb280cc7ee41df9b9b1b373abb9fefaf771d0",
    "small-vary-help": "150e29ac60ebbf8eeeaafe31ff708c279c9ec5461ff39eb3d922a27de7d5c905",
    "small-vary-seeds": "55824a39f9f795df22c8978a3473cd1bfd3813b86342057bbb25b7b111a07d34",
    "small-vary-tracks": "40ef1f0b6077582bd1077d7bb547d6241f36ba88b0b61e20bbefef32d3b788dd",
    "small-vary-queued": "939c82afcde20e58f8de3f7aa995f164532d9f4b138cf6d7ab968b37ca1b741f",
    "caption-low-f-eq": "9016ae41a664787abb7f778024ba84e230ac3250b1fe5299d7c42446f156d99a",
    "caption-low-f-scope": "0da57e61f1af90d017e70b8336e6aa2e32ef4bf0b023cdca8d8c5ca17e31ee96",
    "caption-low-file": "54e6173b47f430ea76c61f8d418cc9a5f30cfb53820c4196dfc6a9e5b2163fd9",
    "caption-low-fill": "3e430a65e6985ff2a98caea34225e5c1ee2d86e90f3fda02689e6994a1df5872",
    "caption-low-g-eq": "3d6675e987efb1ef3ed36fccc7c9b66f53ebc583be06f21b173b20650796a4a1",
    "caption-low-g-scope": "436de8e9d5d99ad351873e629260d50aab1cb05bd461711f05f5ecb918682b2f",
    "caption-low-load": "38a162504dbe195861609d61b88a90d9f9833884af1165b1bfb58ada58ddb5ac",
    "caption-low-play": "a3e272ba24edbbe0aacc7897a5ff75e7ac7e9d17887621c45bc9e6790b543335",
    "caption-low-preview": "afd2ca6326cedb2ee14054ce12ecdc967188810d24abf2a28952fe9f74bbb5bb",
    "caption-low-tip": "ae0dd016fddb969b7bf2441c1be83083646b936f2c219f6ac5c7c53812636482",
    "caption-low-waterfall": "9db80a76e6bf23b605c68e823fae89d6ecac57fc585604210e69d45627f7599b",
    "small-caption-low-f-eq": "dc09c2b958b7ea59544f1bc8599176759b7a5e3b7cdb5bf9651f82b0f1d10b8d",
    "small-caption-low-f-scope": "e92d02bb2e9593f6d254284fd03e22193fb5e0adfc1af19eaebe0243a869773e",
    "small-caption-low-file": "91ec975388ec96655a5e104ca984aa84e334d1a69e2bb8219296b08db53d962d",
    "small-caption-low-fill": "1a659b13d575e16bb894e19b2bbc5f9a0dcec70b15632af6db96ae224c272ee8",
    "small-caption-low-g-eq": "1038beec01603aa025137bc98a2f88c95330d5bf4069ef51148267929d0c1a86",
    "small-caption-low-g-scope": "fbb7a8c42a5c1bccf6891fc9cb2de350eba399522d15c03621eeab656fe66281",
    "small-caption-low-load": "2b646f57fc79e49d8a5cdd29c20124651bb9ced96f9c974c2474d05da57d8c62",
    "small-caption-low-play": "043500b1a88b9edb0c3efac3d9f37e9030c36ed33983c8576c6314cf71e53743",
    "small-caption-low-preview": "073f69b258cfe6c81c20320c79c586494546a01e6beed299de421a052a05b76d",
    "small-caption-low-tip": "ea60e35f1127bdcc59ccec280aa5d5fdde0174b21da3c9abb584c2d84563cd08",
    "small-caption-low-waterfall": "b844f2012977e49cb4fb6a0696b9fa4ceb50d9559f45ed4eb023e1a1074c0b19",
    "square-caption-low-f-eq": "97dca8788d17686586c8060d1140ce3121ef26f6b7153c61678eb9922b51746f",
    "square-caption-low-f-scope": "9137a20d9f57edf75b1062c3011d1ea8d46fb7da3355439a39d54b2904322340",
    "square-caption-low-file": "7aea6ec212e68c6bb6b38fccb3d3894d7ef151423690f9e86e8cf2a6c73d2e3b",
    "square-caption-low-fill": "8c94bf2ddc839a0dad51a409f0dff552d53609e159edb772d2181bb10521254d",
    "square-caption-low-g-eq": "487a94d4c76c7d2c73f7e0b3ac663c01a0771a0b8be3c7203ce977aa3a680c52",
    "square-caption-low-g-scope": "a8398e1fa3102205eff2462306ed1e4dfa57cc6bb472bb376973083b2fd7393f",
    "square-caption-low-load": "09c59ba3d952bb264079870c3cafadaa5b09895d346f286846f3e880be991625",
    "square-caption-low-play": "c8b7c6cba7a34bafb529ccc2172402ec4e6566ff531d89e1b4e8a7e25d57fca7",
    "square-caption-low-preview": "39ba69f7c3fd9aed3cffe7afc40401e2fd3b5e70e56d60e4fd91d01a9579160d",
    "square-caption-low-tip": "db15cd02c589ef7e8705c940463bced91f90e0a7892f830b66c0d45e3c97359b",
    "square-caption-low-waterfall": "ff20eb7c3aeb8900e0031a121d26e3d211092a3e39006d9a5ccf49da18e8651a",
    "caption-arrange": "8822892c7cb22275ed66f67cd96861eb67d969e4ace675d636c30f97be9048d3",
    "caption-menu-help": "52e5638b76d52f36983c033cab2e78cb203b6a4a9df4786d89c3245d1f70ba2d",
    "caption-menu": "e7de82e3cc6dcb8f8a4b2fd45230ea71571e58e5396854dee80aedf0e47630b7",
    "caption-play": "055e3f213846f9a0e3e51ad30643251f74922b3e00ffba45df870fe1d9f59af4",
    "caption-row-help": "76634e496f44519a716385aea6943902120fbf77a2c42aa2dfde52618eb86621",
    "caption-row": "303bbdfbc4e9d4ef0f9082c5991eaec5094dfb3c9eef5b30106efa0b6649b88e",
    "caption-view": "3ac24270b435e1895ba6fdb2937174403be4d528cf2870bdc2d4b0e12500d802",
    "caption-width": "e3df5c77e39ff2b190822ab904e00f7ea3fbe3278124fdafc749931037615265",
    "small-caption-arrange": "9cb670971770595bd75320a3ba50e30a93ccf45b5bc30eda531de3e9e41e587f",
    "small-caption-menu-help": "dc74fd394922c7d5de1e1a86945f0e6e63d61e23de2aea0af3f043cd85ba07a9",
    "small-caption-menu": "85e3a06d94e196c5fe226cb494cbfecba9b0319d4bb83019cb3fc19be3a923ad",
    "small-caption-play": "9900d7a929ad47a6b1eef146c3c2061c52875a91954ff67f2b79be9cd76f3a62",
    "small-caption-row-help": "b02550d2a81eab22d7fc8b630ee36c30f38083ec754e2b0803a4bb0f5b983e96",
    "small-caption-row": "e7b96e2a9b7a93a29d56257961371ea0996c48a6e377743908501e41bb341b4c",
    "small-caption-view": "83619095ff0d3d8c134652a3d92f9cff5a99c6feed393db4ac32a08c77283ae0",
    "small-caption-width": "1ca9fa5a67e7e91be1a8e4259cfca19f4d484f6882710e9cb5494ed0a3beda7c",
    "square-caption-arrange": "195eb0ec9d918e3512b280c7610be7a009dcbdde0675c3044a14294be7d27d0c",
    "square-caption-menu-help": "1e38a7c35b6776adbd336f459bcfdadc75a8cdacd5bcbb41c8f65d728c215dfe",
    "square-caption-menu": "b8524094f7baf426c55b008bb11667618b103ff434749796aa6f56e22f64ebb6",
    "square-caption-play": "81d2f6796e2d9df63be2c597eaa8a208d64f5ebe81f6baa63026f9a4a052bdd2",
    "square-caption-row-help": "1269155a8317b6f7ce76894480fa9cbefd089bbfeab9ca120ad3b8d4bc12415a",
    "square-caption-row": "568dd4b52a990353bdcefcdec18aa6e4c961f0d7107e1c7d848f6f3c921f8634",
    "square-caption-view": "06c65c2c934617828722acc26b7357c306c4176f43839dc521a22e0976eefa2a",
    "square-caption-width": "871d68bec484595fe3409af69008ac542f1bddcf5eedc59b50fe2981e15392ed",
    "sound-trim": "355e737dc747389882ec48bd003402ff8d744a2d65b55a70803b4c94096bc358",
    "sound-trim-help": "60a3a98b8691100f54c1634be0367271ff14676e1edb64230b5ebf126b9a36e2",
    "small-sound-trim": "727ee1ea1da4f761e4eb894d8c14cdcbba6a2592391014be9a7f6c5ced0f0860",
    "small-sound-trim-help": "2a37b76dfb1555ee39daad47e2b8dc85c9003df9ddc04f0cc84c9831ef0d05a2",
    "small-transfer-cooldown": "b0964c68c9189eb6392bae61c6c80a66705c3fd4448ed5d9747fd1251eb9a278",
    "small-transfer-help": "c22db9660bebd479cf2c7b41f3ce9b967ebf68abccf59da015f6daedee58d8d7",
    "small-transfer-no-address": "7111fe1b50709160c67b0c2f6a9ac1f6685bba30cbaeb3384f57c0b4f04dd59e",
    "small-transfer-renew": "5cb7ddddba1155b5eb3cdb77627de870c04cf033fb2f58200bad1491021c49a0",
    "small-transfer-start-first": "01af791c2822ed9773c3f314c3650c05f148b7c5774eb96baa1f0d97a8742866",
    "small-transfer-switch": "ed97239484686bc9ea5db0f0082d64bee25383b5d74ec713a7ab1da3f1e3c08a",
    "small-transfer-unavailable": "a5e0a69ac959589997da02d0d84bdb071c776f0916f8517e73dd83704ad73bbe",
    "transfer-cooldown": "f6e214636f8ec935774c0a06ddb51de209095a40f7df7d57aa68d648bf1ac5a4",
    "transfer-help": "0310fb26e458bc066409b92622e59ac838d6ae54d0faba6c90ae5f0956503090",
    "transfer-no-address": "0671f9b60fd6be8f64490423ba45897d8e6d69c86e7e6440d0be258a1a52bf5c",
    "transfer-renew": "1c964eb993b7bf96222e3cc97332d4a28fc99ba33d9927a9bbac0aface6e64d8",
    "transfer-start-first": "efb81fca6fa6857a6a638cdc45977462b18e784999527934b09d406dbd6c00a1",
    "transfer-switch": "9b0101422503a35020d5a051584e1836d7749382263d229ede96e19e2d76dce9",
    "transfer-unavailable": "16d4b0ed06913b88717769076a967b75d40bd1b7a9bc0aaf4891bd00202fc97a",
    "small-transfer-new-address": "94b165f0a5aa8582651081d92f07ea2e5b8cb738fd0b4650baa182ff01ac34e2",
    "small-transfer-waiting": "501a69ed54f2102ea87605b23df0adc2a5ffb8bbb3536e01b98b65503d055d91",
    "transfer-new-address": "2b1ea61a6e11da8c1d166cbe57cbcad164af97f24d29c2549f07fb1e01cc2ae2",
    "transfer-waiting": "41e9ecdc9b8547066b5d02d59c1c81af1d985a73c557fc3279b2fc091e30d2d8",
    "play": "ec172117fc20a89461bbe4cc3c21418a6e90b312bd868c40a2a763221888062a",
    "sound": "d5fd3797e3e202833837666bb26bebced11df2ee946e78c138dea7a9a4bb664b",
    "simple-song": "6b177c9603e4398a0c70d9a892a99316908bea26f3c4ec3c7f10ddb5e68888c6",
    "menu": "0c9c048c31a5d322318fa586bd6b21fb342c2da1165b85ffdc9a300fad05e4fe",
    "scale-simple": "91ae94a2cf6b75ab554c2afc431fe9bb49f146f1c6487b6b5f430995d70e5280",
    "sample-edit": "1c365b5bf1a864c478d1ebac9310f9003843c1bcc86e9c228d560023957d0037",
    "midi-out": "4fc3834ffb4e8ee93caecb727a07ed81e71a07ccd2d12a61625bfea3630918cf",
    "meter": "5edf976256c1f8667125dc0379f1e849adf24424b31d078902746c29600ec901",
    "fx-delay": "91cd59a4418633cb0705013c13f2c84757b7c798408d25cfd4fa40bf846f02af",
    "chords": "a4f01e17afa4e0f499bd8b63a088f1a2dfd0d078f104e19d848546f2bc5b4eaf",
    "help": "3fbb22a4d439d6f562832ca34d68d54274c48fa6dae0984646cdd0aada545b5a",
    "no-input": "67df2f62ad4be865be7514b04869ed6b27261ae85de241ac3621b9ceeab831f2",
    "patch-pluck": "4bfadbbb04ae585ca77ddd78ba4086a9cbf47ead8eb1af2c40e288cc9eedd026",
    "patch-granular": "75e26dd7c6debeeebcd8d541a9e53fd5384f12fc664c026eeeecadfd7517beb9",
    "small-patch-pluck": "daca59319f856927f320957bffecbbfce901ad755f0e8989c76f94ca621dac71",
    "small-patch-granular": "f329bde4a07b350e5b7772ea43d1232c751fa245ee1f151a9eb8511ca5c218b4",
    "play-loop": "a6739e5889aae872d98ba2ae18eaa3d385c1b7ec7446354b4d9931b2b2a114b7",
    "header-worst": "5735d84960368cfed96675090e9938613e434a61754e47cb4a3558459fd9050c",
    "categories-19": "af43b4e1fd95eb5713f3a3df8066db06d0ee52f0f7e29a5971f284564516e8a4",
    "small-play-loop": "817be3f0c5cba12d10bc0a056179a08b4226493137e625f0ae9cdd9a2511c63b",
    "small-header-worst": "cde3f0568710c5cc87f742ed2a7baa694bbc9d63000d865bd5c0ef6191653a9d",
    "small-categories-19": "345c832d9963db25c380c3113a27369c38bbc234478c6ae2e294fcceb7891ac8",
    "confirm-new": "625e7c752b8b8499b70266c2ac250bd8306bd1516e48bab549da78702bec97ca",
    "confirm-load": "519eea0be88edbd781fd1d36cf9c5549f7137b103fa449629ad61a7e65e4b5ae",
    "confirm-save": "b11b9f55ca4ae711d32152059719f13d742a775f32f2fb80c18c9375bdae8609",
    "confirm-remove": "a3e2af5179f548a71d54b174f1bc8ea764adb06f5268b1a9c347dc67c354e2ff",
    "confirm-arrangement": "28fefc36de33fbacb7181f53064ef57495bede73e40187bf2d8a0a7309ea2f97",
    "confirm-loop": "049b46ddf6fee4fa63a44cea6a7f87be0e6cd2581e121eeee6009243a32f32e9",
    "confirm-layer": "125c9b1c6dc4ffb3c14f8783556229c55eff158e91e397a465f5bf5372180e65",
    "confirm-quit": "16407d46b5004ce5908c9c2a40bdd2f06747aeed2e208d9380c0c9998fe04c0b",
    "confirm-change": "2f52a3bc71f29b3bd7091b631cebacf195a884caced885688a62852bd96aa7b9",
    "confirm-tempo": "c8da31d839cc77ffaebae4641f80089bd3a37a62718b4f574b41ca19d2f891ef",
    "confirm-markov": "4edcc04fd453eb812b24717792fc905685691d0a075395c2153cf9215e6f90c4",
    "confirm-moves": "587eb9847d49812f5154ef890fd3a5aace54dc668eca5e255be4f2dcbc47d84a",
    "confirm-replace": "5b1c1586a3d84f9e4e6ac0a503f9e0ab5ae45a09b4be8e0a5b3a771560dc260b",
    "confirm-scene": "0da9d8b94d74dfb714bd29d333d772f71e0edf98c908280e15d6b4a12bda1f2b",
    "confirm-rings": "6c535de40eba1e9ea354a69d90071922018035820cc396f785d57b9b5c2fdcc4",
    "confirm-seed": "1a85a21c0882d813da816d97503927b6875e69aa675047c763a57b6fa8296ac7",
    "confirm-buttons": "993ddcd732e2e4f690d0d689aac8650ae4407e3e7bfa78166f468748ac0a519f",
    "confirm-sound": "02e69e19d19c176a3fc72840313491962a32b86ab602b107eadf8ae455c7d5db",
    "confirm-sample": "4f3d0c1ae843d2fe7f4f5d6f6050f63c521c5a8732b27ec95a41bf9fd415ff6b",
    "tab-play": "1524ca0c2de535730e2794a3d98ad84ed12adca9bb8428fa58a69d02906a280d",
    "help-play": "750fe4305767e25c01b8b4deb8abee8d8d91a48a6c464845b8fd90d3b0ad6238",
    "tab-sound": "563dae1b0ea8440dea0e4034501618b29b6dae720a6a2bb43a898a22188bda42",
    "help-sound": "9f76290e7eeb149f7338c16d38a15a0010416b6f39fe5725490aa7f13ab035b7",
    "tab-tool": "df08248fa40c3886ce655ac87371b0af2cdcaff648501bce1fd3776a228b303a",
    "help-tool": "041d844e8eabb0c1b510c67d69a26b0f815782c536662960a143c971d5cad6af",
    "tab-sample": "a4b737ece66b853e3d06c0ab86aa57a513aecaa8892bc050d89ae911bc07287c",
    "help-sample": "df75b8b496a8840c9b18c96f4a9bdb11ff9e2a129c095aba2457fe1b95bd5941",
    "tab-song": "7d20515cd67b09f8a3ec77cdd9d71ce2fb6d8c36890b2c986ace9f9822c5154c",
    "help-song": "ab7c6fb62cbf9086bbdd78a293b230865bb4998c340b3982e174945660739225",
    "tab-arrange": "86bf41196325503989e1be3ae4ab1d0f55fe4de2dbab66547072872f6643a486",
    "help-arrange": "8d95cf7aa1f7782879eb59e51b9f4f83579d6f42325a9ac007a605f2555d5529",
    "tab-sequence": "64f1e00acce6fc3236a152f41bd4851b55f69ccabb3e35f4d274f3f0994ff87e",
    "help-sequence": "1ce1d9750c26f3dcc6058085aca4376fe58b7890d8e6f63505817a133b076a85",
    "tab-chain": "dcacfbc938ff67207fe81976c5bfe06c325de3d25798b5834e257c4f7475e21e",
    "help-chain": "78e5706129c22bd43ae90586e0f9de1f77584c55f9faab0ccadd3a84cf7c464f",
    "tab-phrase": "3c60e871267a5e7873a38365b89b206c11a32eed61edaf291c9996bc4b05911a",
    "help-phrase": "68199efd8e360b1679463fd751ab94438cb569c0c0b718d0b67bf1f6eb5b7765",
    "tab-mods": "e0e099efc5b3adfb1b3d9fc50507503aba80ded74bd771898fe593c559520653",
    "help-mods": "a1efcfc8688120aa2e4781311588655db24822e57e455f158567e32f29be62ab",
    "tab-fx": "c80d8d590e36d684450be2ccf8c4a1f783dc770aa54d70311d7c8bf109050a6f",
    "help-fx": "d92ea078d451a38fef6eb23cb55071825c34e2e5954bf2b088539fea23d3fdff",
    "keys": "a4d816727810ab6684ee47e5f855d4b6da972fe26b29dea93d48278fb16d528a",
    "help-keys": "23f68b376ca3f36b06f71a6955f7a32edf16bd36d72c32a6935b0184f519cf20",
    "help-more": "3e13b29f2504585d34364895621a0109c501679790a7d919b277a87e9d190f61",
    "tools-1": "57569519d17b116402c971f152e4826db8370dd2b874c221ee5ddaf82565f035",
    "tools-2": "5e9d69c4fb4826e7915f0ce6be2ec9b6db77e1409dbfeff7975f9cd11c817a0c",
    "tools-3": "a9478a6f932c16ef38325e8712052b820804946d8f4be4eecb42dd5f17e0a7b4",
    "small-tab-play": "0b8b0eda6c3abef0d575bc71e869cd2b7549ab1cfb614a4509c50051cc89f92e",
    "small-help-play": "553f66ced83e350a42e9d71b788e1ae5e26b9e0cfd8136c58d9606af3be7b3d3",
    "small-tab-sound": "aecbc131abc8b4fb46fce2fa5ea12b90523e303864954f94f19761deb53ba2f9",
    "small-help-sound": "5f67c2006c789d8dcd789e1887779584a330dc34454b7fcec6b16678fb2c01d1",
    "small-tab-tool": "dde0be128f4067cc221f7470d07779d0dc44b982087d1be07211500dcda6e445",
    "small-help-tool": "757994325a6da8d7d922869ef2f55cd30fd9d9287821291344d19605bbcd965b",
    "small-tab-sample": "8a23cbe7a93dc09afca997f03ffdcee1dc7c263cbebb5e5ec1b040b712926859",
    "small-help-sample": "ee72831e29672545f7a54025e62a565c14ecb4a8689365b8d4131025955d8590",
    "small-tab-song": "87794d1f56234825b7e2be01d13130a84ea93f4866c93d263a31c5d44d09af3c",
    "small-help-song": "78f3866f096cc16c6d021f579be148e27a2938acf17218a16b44c128972c88b9",
    "small-tab-arrange": "16be7850f064a707bb52d202bb608e648b732375c77328564f4c28ec5d626122",
    "small-help-arrange": "0cfde54d4a9ffdec6a10cb84e97f9f0f5f3f949b885483d4c310c51484a4a247",
    "small-tab-sequence": "71075ebf95cdbdb37d7a7eff6ecbbd095af0b4e6995c5c10a199ec1de5d02584",
    "small-help-sequence": "3a2131cf281c76891c898f2c2c1f79d1cd742229fb581a308c1250901e62e0aa",
    "small-tab-chain": "b4f0a89f2615426475c03b3543d33689a4f135fdede23de6ccb2ac909552bd97",
    "small-help-chain": "5d01f9e811a7454c781c1ad40bd5f284f099ab1a9160c3ac6f221e1dabb9b9ef",
    "small-tab-phrase": "6f783dd6d9beb29ade5ea380a359521bf3521e8eb426eaf7e71f75142f319e73",
    "small-help-phrase": "d40babee9f8fdb5251c199eb8e0e0fdc2cd53731609c669630d2b6ecf200e6d3",
    "small-tab-mods": "7aa99f029ad0628286307362031b014b6143b3701a08fe2fcf2d1309fbba3530",
    "small-help-mods": "a1958243456e42baab40bb214bba7195e62a8aefa7267c58223b86768cc6f3c0",
    "small-tab-fx": "21b39b21f1e4624d8aa1b8cdc5bd20b71e491f0d71c0c2011acea18ef3851528",
    "small-help-fx": "8aa8c0f1ecc6a51425f88ac343b05f53ebbe134384040b8322abf72df013801a",
    "small-keys": "cd2143be71fbbfa5859acbe3ba0536be3120bc47a5ef128622cc71bb6b451e02",
    "small-help-keys": "8d09d234ed11b32d21301e78137fdb4affd244989de4f72676a11167790e217f",
    "small-help-more": "46c8b9e51defc421831e4055d7bc869a347070a2f851455c9456a99fbf9d1412",
    "small-tools-1": "6ed41adf043a0f26c43550f776399e7efc6db670805bc83ef76052243d3cea06",
    "small-tools-2": "cc1ae36523cee294fedc177f7d5fafba7a3f5582b1ab4a6ae92f96326e6666d3",
    "small-tools-3": "8b33c5444638c1a6708dc40adf673b6c03c4df1f84cc4c9255df366e970d3e6b",
    "small-play-1": "1ad64db736bedbb6eed725fafcb56262aaea1e660b2aebf447b71885b146c2dd",
    "small-play-2": "878cf5496c8e63f8744560838b66f0a3f43b1d75dbbdc052103afc09500ce215",
    "tab-view": "96e4044c4a84eb93d0be77dd0fa595a79f6cc4682816162868bbfebad94febdd",
    "help-view": "c20178bbd923ab76b0cdfa4aeba0f4a06fde283225518f47bedfa41e4adc7e44",
    "view-eq": "d733b089096f2a5183ee788c3be5f2dfa72169dfceda7de7e4ca01893a210ba9",
    "view-eq-full": "f5fe5ee897854b3388bc5257ea3d3d8c86ac8dbfb9a630ab84dd83f1eca11c3a",
    "view-waterfall": "2f53f665b3ef217a92d7f03510e0bcf19974897a09c0d2f7625ab6cbcde58006",
    "view-waterfall-full": "5895c71218a6340038b692ba0b53e9e05af3da4a9c0374ced8be1afdab231cc6",
    "view-scope": "219cc29d986cbefe84f6ed14daee93b8e2f6ee08cf67d69fa75dca0f8eb37b7e",
    "view-scope-full": "ab36c9458c9f8a75f0c5256a573b8af203a46e515221eb95b0ae4aaf9eaf61c1",
    "view-orbit": "74d6351de57daf3f89b7bee4535b6b8874cb3965e22f14140b8d11f26777fc90",
    "view-orbit-full": "bee024dd2631fcd4f4b8651c25b97d5ed9f4f0b5c9894f758be6d4a0629a15b2",
    "view-idle": "2d3f93a87e45c12d17d4e8ea0b7938a0d5d8a2a7a13fab096df85771528cc042",
    "view-menu": "de7aecfe9f1fcbfcb3cf0994b3f1da8d11bc625926f716ab26da5e352b6ca543",
    "small-tab-view": "290bc4ef31ed2b891bf61faf87ea001f8df65e1f78311baf65c3a3ac1248698e",
    "small-help-view": "1315be3b61e9176a891d05c8e25b67b05050fe90f5c6327594f702201cb4e6c1",
    "small-view-eq": "bef8aae565e2cbd1633b4ac3c43566799fa963b64e35f9e93e19bfb2f2c6e368",
    "small-view-eq-full": "183bbce2fc583cad8794a98ed35da01cae3c87f27dcd7414be5bc00f45b3a3cb",
    "small-view-waterfall": "01a0a3f837cf393cdb19322d819b5bf49be6ae212218cfa8b71899119de0ce21",
    "small-view-waterfall-full": "c920e1850b3522984a4ea87fdcaa3d527ebcb0ead48e323d2686fdcaca737393",
    "small-view-scope": "0ed768602ff3f87b925eb55bc13539c8849c5b77530d9d229699edb71e0a0af8",
    "small-view-scope-full": "d7671f37cc650a904fd56141a37d5290b9e650dccbfb4328d57d046498cdbf0f",
    "small-view-orbit": "3db433b0f42ddbcf31e403173f10561ae991098055b681dbcf6aaa4c9eef7571",
    "small-view-orbit-full": "740cef0c257e063f468ac1a5d186408ab617c5f7884052b42fb8ba411ba20c2a",
    "small-view-idle": "078983cc78e186ead04b4ea69ce64cd4dff018abae8f89c489ed1e2e3f6191b4",
    "small-view-menu": "ce436f67fd7baa85616059225f8453251c9824f02cd1922bb8b7a342811f85df",
}

confirmations = tuple("confirm-" + name for name in (
    "new", "load", "save", "remove", "arrangement", "loop", "layer", "quit", "change", "tempo",
    "markov", "moves", "replace", "scene", "rings", "seed", "buttons", "sound", "sample"))
status = ("play-loop", "header-worst", "categories-19")
pages = ("tab-play", "tab-sound", "tab-tool", "tab-sample", "tab-song", "tab-arrange", "tab-sequence",
         "tab-chain", "tab-phrase", "tab-mods", "tab-fx", "tab-view", "menu-export", "quit",
         "stick-tracker", "stick-loop", "stick-stopped", "stick-filter", "stick-throw", "stick-pluck", "dialogue-play", "dialogue-picker", "predator", "markov", "sound-predator", "sound-markov",
             "dialogue-help", "dialogue-mods", "forces-song", "models-song", "forces-play", "spring", "magnet", "sandpile", "forces-mods", "forces-help",
             "forces-picker-2", "forces-picker-3", "sound-spring", "sound-magnet", "sound-sandpile",
             "models-play", "bounce", "logistic", "automaton", "models-mods", "models-help",
             "models-picker-1", "models-picker-2", "sound-bounce", "sound-logistic", "sound-automaton",
             "transfer", "transfer-off", "transfer-help", "transfer-background",
             "transfer-waiting", "transfer-new-address", "transfer-rebound",
             "transfer-start-first", "transfer-switch", "transfer-renew", "transfer-no-address", "transfer-unavailable", "transfer-cooldown",
             "simple-pump", "pump-key", "comp-presets", "sidechain", "compressor",
             "step-sound", "step-simple", "step-condition", "step-help", "step-advanced", "step-phrase", "fill", "fill-advanced",
             "undo-menu", "redo-menu", "undo-edit", "redo-edit", "undo-shortcuts",
             "looper-help", "looper-map", "looper-count", "looper-record", "looper-dub", "looper-play",
             "looper-delete", "looper-clear", "looper-mix", "looper-quit", "looper-load", "tempo-library", "tempo-confirm",
             "tempo-sound", "tempo-source", "tap-bpm", "click-settings", "click-icon", "click-shortcuts", "count-in", "count-notes",
             "auto-row", "auto-setup", "auto-help", "auto-ports", "auto-input", "auto-channel", "auto-keys",
             "auto-timing", "auto-name", "auto-progress", "auto-picker", "auto-sound", "auto-missing",
             "my-save-row", "my-save", "my-sound", "my-rename", "my-delete", "my-patch",
             "my-picker", "my-pack-ready", "my-limit", "my-pack-warning", "my-sample-warning", "my-full",
             "arpeg-sound", "arpeg-source", "arpeg-editor", "arpeg-mode", "arpeg-rate", "arpeg-help", "arpeg-play",
             "sound-trim", "sound-trim-help", "pack-picker", "pack-missing", "pack-kit", "pack-patch", "sound-help", "preset-picker", "kit-picker", "sound-tone", "tone-editor", "engine-picker",
             "patch-ensemble", "patch-voice", "patch-pipe", "patch-membrane", "patch-analog", "patch-chip",
             "setup-menu", "setup-choice", "button-confirm", "setup-help", "simple-help",
             "input-remembered", "input-fallback", "simple-midi-row", "simple-midi", "stick-setup", "stick-click", "stick-buttons", "stick-xy", "stick-steer", "stick-help", "stick-editor", "stick-knob",
             "tuning", "tuning-scale", "tuning-phrase", "tuning-scala",
             "midi-out", "midi-devices", "midi-channel", "midi-program", "midi-help", "midi-loop",
             "fx-mix", "fx-space", "fx-dynamics", "fx-delay", "fx-reverb", "fx-key", "fx-help",
             "scene-help", "scene-stopped", "scene-saved", "scene-preset", "scene-fx", "scene-loop", "scene-ends", "scene-end",
             "scene-last-two", "scene-last-bar", "scene-play-end",
             "scene-clear-row", "scene-clear-editor", "scene-clear-song",
             "arrange", "arrange-song", "arrange-empty", "arrange-pick", "arrange-scale", "arrange-live", "arrange-exit", "arrange-play",
             "rhythm-song", "rhythm", "meter", "rhythm-loop", "rhythm-sound", "rhythm-source", "rhythm-phrase",
             "loop-picker", "loop-library", "loop-length", "loop-sound", "loop-timing", "loop-source", "loop-play", "loop-slices", "loop-help",
             "sample-record", "sample-edit", "sample-library", "sample-use", "sample-rename", "sample-delete",
             "mic-listen", "mic-level", "mic-warning", "mic-clip",
             "chords-song", "chords-off", "chords", "chord-presets", "chord-pick", "chords-play",
             "harmony-sound", "harmony-source", "scale-song", "scale-simple", "scale-advanced", "scale-root",
             "picker", "picker-add", "picker-advanced", "picker-off",
             "motion-play", "pendulums", "double", "rain", "rain-edit", "swarm", "rings", "rings-edit", "motion-mods",
             "sound-pendulums", "sound-double", "sound-rain", "sound-swarm", "sound-rings", "tools-play", "orrery", "fireflies", "life", "life-draw", "tools-mods",
             "sound-orrery", "sound-fireflies", "sound-life", "patch-sample", "patch-pluck", "patch-drum", "patch-wavetable", "patch-supersaw",
             "patch-organ", "patch-mallet", "patch-granular", "three", "remove", "muted", "off-song", "off-source", "eight", "eight-song", "eight-fx", "rec", "input", "no-input", "keys", "slices", "midi", "play", "sound", "simple-song", "menu", "repeat", "sweep", "advanced-menu",
             "song", "chain", "phrase", "patch", "help", "tumbler", "butterfly", "mods", "fx", "export", "help-more", "progress")
pages += tuple("help-"+p[4:] for p in pages if p.startswith("tab-")) + ("help-keys", "tools-1", "tools-2", "tools-3")
pages += ('vary-track', 'vary-scene', 'vary-sound', 'vary-tool', 'vary-phrase', 'vary-chain', 'vary-share', 'vary-full', 'vary-part-help')
pages += confirmations + status + ("vary-row", "vary-panel", "vary-help", "vary-seeds", "vary-tracks", "vary-queued")
view = tuple("view-" + name + suffix for name in ("eq", "waterfall", "scope", "orbit")
             for suffix in ("", "-full")) + ("view-idle", "view-menu")
pages += view
paths = [Path("build", p + ".bmp") for p in pages]
paths += [Path("build", name + ".bmp") for name in normal if "caption-" in name]
paths += [Path("build", "square-" + p + ".bmp") for p in pages if p.startswith(("tab-", "vary-")) or p in view]
paths += [Path("build", "small-" + p + ".bmp") for p in pages]
paths += [Path("build", "small-" + p + ".bmp") for p in ("play-1", "play-2", "ui-scale", "message", "confirm")]
paths += [Path("build", p + ".bmp") for p in ("button-prompt", "button-duplicate", "button-review")]
paths += list(Path("build").glob("layout-*.bmp"))
for path in paths:
    bmp = path.read_bytes()
    offset, _, w, h, planes, bits = unpack_from("<IIIIHH", bmp, 10)
    assert (planes, bits) == (1, 32)
    rows = bytearray()
    for y in reversed(range(h)):
        start = offset + y * w * 4
        row = bmp[start:start + w * 4]
        rgb = bytearray(3 * w)
        for c in range(3):
            rgb[c::3] = row[2-c::4]
        rows.append(0)
        rows.extend(rgb)
    if path.stem in ("play", "small-play", "stick-stopped", "small-stick-stopped"):
        # Only STEER has a chip. Plain tiles must lose the old blue FX tag.
        small = w == 640
        steer = "stopped" in path.stem
        ink = bytes.fromhex("ffc96a" if steer else "8cbaff")
        for t in range(4):
            x, y = (238+312*(t%2), 75+163*(t//2)) if small else (78+248*t, 311)
            at = y*(1+3*w)+1+3*x
            size = 70 if steer else 34
            assert (rows[at:at+3*size] == ink*size) == steer, (path, t)
    if path.stem.startswith("square-"):
        assert (w, h) == (720, 720)
        for y in (*range(90), *range(630, h)):
            start = y * (1 + 3*w) + 1
            assert rows[start:start+3*w] == bytes.fromhex("101622") * w, (path, y)
    if path.stem in normal:
        assert sha256(rows).hexdigest() == normal[path.stem], path
    if path.stem.startswith("small-"):
        assert (w, h) == (640, 480)
        if not (path.stem[6:] in view and path.stem.endswith("-full")):
            for y in range(421, h):
                end = (y + 1) * (1 + 3*w)
                assert rows[end-3:end] == b"\x08\x0e\x19", (path, y)
    header = pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    path.with_suffix(".png").write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
                                         + chunk(b"IDAT", compress(rows)) + chunk(b"IEND", b""))
