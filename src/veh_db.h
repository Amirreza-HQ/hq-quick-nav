#pragma once

/* Auto-generated from live GTA VI PPSA38500 01.002.001 vehicle metadata.
 * Class source: 0x10141e7ea0..0x10141e9e30
 * EV source:    0x100ddaf800..0x100ddb0a00 -> audVehicleAudioConfig (+0x64==0x116 && +0x68==0xaaaaaaaa)
 */

#include <stddef.h>
#include <stdint.h>

enum qnav_veh_class {
    QNAV_VCLS_UNKNOWN = 0,
    QNAV_VCLS_MUSCLE,
    QNAV_VCLS_SUPER,
    QNAV_VCLS_SPORTS,
    QNAV_VCLS_STREET_RACER,
    QNAV_VCLS_STOCK_CAR,
    QNAV_VCLS_COUPE,
    QNAV_VCLS_SEDAN,
    QNAV_VCLS_DONK,
    QNAV_VCLS_LOWRIDER,
    QNAV_VCLS_HOTROD,
    QNAV_VCLS_THROWBACK,
    QNAV_VCLS_OFFROAD,
    QNAV_VCLS_PICKUP,
    QNAV_VCLS_SUV,
    QNAV_VCLS_VAN_TRUCK,
    QNAV_VCLS_BIKE,
    QNAV_VCLS_CHOPPER,
    QNAV_VCLS_RACE_BIKE,
    QNAV_VCLS_OTHER
};

struct qnav_veh_entry {
    uint32_t model_hash;
    uint8_t  veh_class;
    uint8_t  is_ev;
    uint16_t pad;
};

static const struct qnav_veh_entry QNAV_VEH_DB[] = {
    { 0x006160B4u, QNAV_VCLS_THROWBACK   , 0u, 0u },
    { 0x00ABB0C0u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Carbon RS */
    { 0x00E83C17u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '50 Hermes */
    { 0x015E402Du, QNAV_VCLS_BIKE        , 1u, 0u }, /* FAN-E */
    { 0x0273C534u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Flatdeck */
    { 0x02E19879u, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* D7700 */
    { 0x03FE242Cu, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0x0443B4F4u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '55 Bobcat 500 */
    { 0x04CE68ACu, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* Dominator */
    { 0x05071B2Du, QNAV_VCLS_OTHER       , 0u, 0u }, /* 300-H */
    { 0x0535315Eu, QNAV_VCLS_UNKNOWN     , 1u, 0u }, /* Pulsebike */
    { 0x05CEC17Eu, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0x067BC037u, QNAV_VCLS_SPORTS      , 0u, 0u }, /* Coquette */
    { 0x069139F3u, QNAV_VCLS_HOTROD      , 0u, 0u },
    { 0x070DA056u, QNAV_VCLS_SPORTS      , 0u, 0u }, /* Kit Car */
    { 0x08852855u, QNAV_VCLS_SUV         , 0u, 0u }, /* Baller */
    { 0x0A90ED5Cu, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* '81 Phantom Custom */
    { 0x0AAA8B43u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Sovereign 107 */
    { 0x0B6CD7A4u, QNAV_VCLS_OFFROAD     , 0u, 0u }, /* '77 Bandito */
    { 0x0BBA2261u, QNAV_VCLS_COUPE       , 0u, 0u }, /* '90 Elegy */
    { 0x0BD5F6B7u, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0x0D4E5F4Du, QNAV_VCLS_SUPER       , 0u, 0u }, /* '95 Cheetah */
    { 0x0DF7DE53u, QNAV_VCLS_OTHER       , 0u, 0u },
    { 0x0F51F064u, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0x0FD3CE15u, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0x1004EDA4u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '78 Tulip M-100 */
    { 0x1044926Fu, QNAV_VCLS_SUPER       , 0u, 0u }, /* Tempesta */
    { 0x11598105u, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* '95 Trotter */
    { 0x11CBC051u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Verus */
    { 0x13BBF564u, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0x14D69010u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '65 Chino */
    { 0x16186345u, QNAV_VCLS_SEDAN       , 0u, 0u }, /* Chavos XS */
    { 0x1635C007u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* Vigero ZX Convertible */
    { 0x1677CBB9u, QNAV_VCLS_SUV         , 0u, 0u },
    { 0x16C43D15u, QNAV_VCLS_SUV         , 0u, 0u }, /* Montagne XL */
    { 0x17420102u, QNAV_VCLS_BIKE        , 0u, 0u }, /* '72 Cliffhanger */
    { 0x1779BDF3u, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* '79 Youga XL */
    { 0x17B17BF8u, QNAV_VCLS_PICKUP      , 0u, 0u }, /* Bison 1800 */
    { 0x17DF5EC2u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Squalo */
    { 0x185E2FF3u, QNAV_VCLS_OFFROAD     , 0u, 0u }, /* Outlaw */
    { 0x194C4397u, QNAV_VCLS_OFFROAD     , 0u, 0u }, /* Blast */
    { 0x196F9418u, QNAV_VCLS_MUSCLE      , 0u, 0u },
    { 0x1ABA13B5u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Cruiser */
    { 0x1B0B0C83u, QNAV_VCLS_OTHER       , 0u, 0u }, /* S23 CCS */
    { 0x1B8165D3u, QNAV_VCLS_SUV         , 0u, 0u }, /* Jubilee */
    { 0x1C09F715u, QNAV_VCLS_OFFROAD     , 0u, 0u }, /* Swamp Blaster */
    { 0x1CBC0434u, QNAV_VCLS_THROWBACK   , 0u, 0u },
    { 0x1EEC0540u, QNAV_VCLS_OTHER       , 0u, 0u }, /* CB69 */
    { 0x20898AFFu, QNAV_VCLS_BIKE        , 0u, 0u }, /* Crusher */
    { 0x20FE4623u, QNAV_VCLS_SEDAN       , 0u, 0u }, /* PMP 700 */
    { 0x2189D250u, QNAV_VCLS_OTHER       , 0u, 0u }, /* APC */
    { 0x21EEE87Du, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* Packer */
    { 0x220B7718u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Pontoon */
    { 0x23CA25F2u, QNAV_VCLS_COUPE       , 0u, 0u }, /* '32 Hustler */
    { 0x255FC509u, QNAV_VCLS_OTHER       , 0u, 0u },
    { 0x25676EAFu, QNAV_VCLS_BIKE        , 0u, 0u }, /* FCR 1000 */
    { 0x258C9364u, QNAV_VCLS_SUV         , 0u, 0u }, /* Astron */
    { 0x26321E67u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Lectro */
    { 0x28B67ACAu, QNAV_VCLS_PICKUP      , 0u, 0u }, /* Contender */
    { 0x28EAB80Fu, QNAV_VCLS_COUPE       , 0u, 0u }, /* 8F Drafter */
    { 0x2954A08Au, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* Iota */
    { 0x2A083060u, QNAV_VCLS_COUPE       , 0u, 0u }, /* '90 Lasso */
    { 0x2B7F9DE3u, QNAV_VCLS_MUSCLE      , 0u, 0u },
    { 0x2BD3B846u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '55 Stanier */
    { 0x2C01994Cu, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0x2CEDEFADu, QNAV_VCLS_RACE_BIKE   , 0u, 0u },
    { 0x2D6D913Bu, QNAV_VCLS_BIKE        , 0u, 0u }, /* Alvino V1 */
    { 0x2EA68690u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Rhino Tank */
    { 0x2ED87C6Au, QNAV_VCLS_DONK        , 0u, 0u },
    { 0x2EF89E46u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Sanchez */
    { 0x2F03547Bu, QNAV_VCLS_OTHER       , 0u, 0u }, /* Buzzard */
    { 0x31FF82BBu, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '67 Transgressor */
    { 0x32237D9Fu, QNAV_VCLS_LOWRIDER    , 0u, 0u },
    { 0x32B91AE8u, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* Biff */
    { 0x32F45821u, QNAV_VCLS_COUPE       , 0u, 0u }, /* '93 Arcturus */
    { 0x33F2DEA5u, QNAV_VCLS_SEDAN       , 0u, 0u }, /* Stanier G2 */
    { 0x345B8F37u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Hydroblast */
    { 0x34CFA6FAu, QNAV_VCLS_COUPE       , 0u, 0u },
    { 0x34DD8AA1u, QNAV_VCLS_SEDAN       , 0u, 0u }, /* Intruder */
    { 0x35D92731u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Furrow TC 2350 */
    { 0x35DFC5AFu, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0x35ED670Bu, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* Mule */
    { 0x36848602u, QNAV_VCLS_SUV         , 0u, 0u }, /* Mesa */
    { 0x36D6ADBBu, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0x36F2D2CFu, QNAV_VCLS_SEDAN       , 0u, 0u }, /* '19 Buffalo */
    { 0x37B4D614u, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0x38DBF713u, QNAV_VCLS_STOCK_CAR   , 0u, 0u },
    { 0x3944D5A0u, QNAV_VCLS_SUPER       , 0u, 0u }, /* Furia */
    { 0x396E7A82u, QNAV_VCLS_OTHER       , 0u, 0u },
    { 0x39D6779Eu, QNAV_VCLS_OTHER       , 0u, 0u }, /* Duster */
    { 0x39DA2754u, QNAV_VCLS_SPORTS      , 0u, 0u }, /* Sultan */
    { 0x39DD8BB8u, QNAV_VCLS_PICKUP      , 0u, 0u }, /* Reclaimer */
    { 0x3A196CEAu, QNAV_VCLS_SEDAN       , 0u, 0u }, /* '98 Feroci */
    { 0x3ADB9758u, QNAV_VCLS_SEDAN       , 0u, 0u }, /* Sugoi */
    { 0x3C4E2113u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '64 Coquette */
    { 0x3C7261B2u, QNAV_VCLS_OTHER       , 0u, 0u }, /* 500 */
    { 0x3D29CD2Bu, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* '74 Youga */
    { 0x3D961290u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Como */
    { 0x3DEE5EDAu, QNAV_VCLS_COUPE       , 0u, 0u }, /* '85 Blista */
    { 0x3E3D1F59u, QNAV_VCLS_SUPER       , 0u, 0u }, /* Thrax */
    { 0x3E5DC117u, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* '83 Moocher */
    { 0x3F119114u, QNAV_VCLS_OTHER       , 0u, 0u }, /* 020 */
    { 0x3F707695u, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0x3FC5D440u, QNAV_VCLS_PICKUP      , 0u, 0u }, /* '84 Bobcat XL */
    { 0x418215C2u, QNAV_VCLS_STOCK_CAR   , 0u, 0u },
    { 0x4339CD69u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Aerobike */
    { 0x43779C54u, QNAV_VCLS_BIKE        , 0u, 0u },
    { 0x440851D8u, QNAV_VCLS_SPORTS      , 0u, 0u }, /* Comet S2 */
    { 0x44546439u, QNAV_VCLS_OFFROAD     , 0u, 0u }, /* '73 Injection */
    { 0x44623884u, QNAV_VCLS_OTHER       , 1u, 0u }, /* Caddy */
    { 0x446E4517u, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0x4543B74Du, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* Rumpo */
    { 0x457926D1u, QNAV_VCLS_SUV         , 0u, 0u }, /* '70 Riata */
    { 0x45990315u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Ridgway */
    { 0x45D56ADAu, QNAV_VCLS_OTHER       , 0u, 0u }, /* Ambulance */
    { 0x462FE277u, QNAV_VCLS_SUV         , 0u, 0u },
    { 0x46D98AA4u, QNAV_VCLS_CHOPPER     , 0u, 0u },
    { 0x46DFA44Fu, QNAV_VCLS_CHOPPER     , 0u, 0u },
    { 0x47BBCF2Eu, QNAV_VCLS_SUV         , 0u, 0u }, /* XLS */
    { 0x483CD1D0u, QNAV_VCLS_CHOPPER     , 0u, 0u },
    { 0x4912DA6Au, QNAV_VCLS_OTHER       , 0u, 0u }, /* Hemming */
    { 0x49863E9Cu, QNAV_VCLS_OFFROAD     , 0u, 0u }, /* Marshall */
    { 0x4A48C34Cu, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0x4B2D2D9Du, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0x4B70D427u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Nightblade */
    { 0x4C11961Cu, QNAV_VCLS_RACE_BIKE   , 0u, 0u },
    { 0x4C3FFF49u, QNAV_VCLS_MUSCLE      , 0u, 0u },
    { 0x4C80EB0Eu, QNAV_VCLS_OTHER       , 0u, 0u }, /* Airport Bus */
    { 0x4DC079D7u, QNAV_VCLS_SPORTS      , 0u, 0u }, /* Growler */
    { 0x4E393796u, QNAV_VCLS_PICKUP      , 0u, 0u }, /* Montagne Pickup */
    { 0x4E4EFE36u, QNAV_VCLS_BIKE        , 0u, 0u }, /* SFB 1000 */
    { 0x4EBCB975u, QNAV_VCLS_HOTROD      , 0u, 0u },
    { 0x4EC25B53u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Lombike */
    { 0x4EE74355u, QNAV_VCLS_SUPER       , 0u, 0u }, /* Emerus */
    { 0x50A8BEE2u, QNAV_VCLS_PICKUP      , 0u, 0u }, /* Bison 3800 */
    { 0x50F2D941u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Dibnah */
    { 0x5255A737u, QNAV_VCLS_PICKUP      , 0u, 0u }, /* Sandking XT */
    { 0x526C57B9u, QNAV_VCLS_HOTROD      , 0u, 0u },
    { 0x52DB01E0u, QNAV_VCLS_PICKUP      , 0u, 0u }, /* '86 Rancher */
    { 0x534C361Au, QNAV_VCLS_HOTROD      , 0u, 0u },
    { 0x56CDEE7Du, QNAV_VCLS_SEDAN       , 0u, 0u }, /* V-STR */
    { 0x56D42971u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '72 Tulip */
    { 0x57A536C6u, QNAV_VCLS_SEDAN       , 0u, 0u }, /* Lowline */
    { 0x58E49664u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Lifta */
    { 0x59E0FBF3u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '72 Picador */
    { 0x5A82F9AEu, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* Hauler */
    { 0x5A9EC131u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Brigade */
    { 0x5C2DA8FAu, QNAV_VCLS_RACE_BIKE   , 0u, 0u },
    { 0x5D0AAC8Fu, QNAV_VCLS_OTHER       , 0u, 0u }, /* Airtug */
    { 0x5DBBF4BAu, QNAV_VCLS_OTHER       , 0u, 0u }, /* TH42 Telehandler */
    { 0x5E2E6CB6u, QNAV_VCLS_OTHER       , 0u, 0u }, /* CR5013 */
    { 0x5E8EF6CDu, QNAV_VCLS_LOWRIDER    , 0u, 0u },
    { 0x5F1CDE43u, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* Spritz */
    { 0x5F677EC0u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Shasa */
    { 0x615872F5u, QNAV_VCLS_SEDAN       , 0u, 0u }, /* '71 Parkland */
    { 0x61B99994u, QNAV_VCLS_RACE_BIKE   , 0u, 0u },
    { 0x6229AF54u, QNAV_VCLS_DONK        , 0u, 0u },
    { 0x62D848C4u, QNAV_VCLS_PICKUP      , 0u, 0u }, /* '81 Walton */
    { 0x63171D46u, QNAV_VCLS_SPORTS      , 0u, 0u }, /* '64 Mamba GT */
    { 0x632F5612u, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0x65AC24F1u, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0x65BCA221u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Pumper */
    { 0x6827CF72u, QNAV_VCLS_OTHER       , 0u, 0u },
    { 0x6882FA73u, QNAV_VCLS_BIKE        , 0u, 0u }, /* '72 Enduro */
    { 0x68874308u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Cretacean */
    { 0x68A5D1EFu, QNAV_VCLS_COUPE       , 0u, 0u }, /* Cypher */
    { 0x69F61675u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Clarion */
    { 0x6E42F79Bu, QNAV_VCLS_RACE_BIKE   , 0u, 0u },
    { 0x6F946279u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '67 Yosemite */
    { 0x7074F39Du, QNAV_VCLS_OTHER       , 0u, 0u }, /* Bulldozer */
    { 0x70CB15B3u, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* Guardian TX2 */
    { 0x712B218Cu, QNAV_VCLS_THROWBACK   , 0u, 0u },
    { 0x72C66294u, QNAV_VCLS_HOTROD      , 0u, 0u },
    { 0x7324E3D9u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Erode */
    { 0x734C5E50u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* Gauntlet Hellfire */
    { 0x744CA80Du, QNAV_VCLS_OTHER       , 0u, 0u }, /* Taco Van */
    { 0x74FC6096u, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0x7721AF4Bu, QNAV_VCLS_THROWBACK   , 0u, 0u },
    { 0x77B518F2u, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0x77F52591u, QNAV_VCLS_OTHER       , 1u, 0u }, /* '32 Golfer */
    { 0x7836CE2Fu, QNAV_VCLS_COUPE       , 0u, 0u }, /* '85 Futo */
    { 0x78529595u, QNAV_VCLS_SUPER       , 0u, 0u }, /* Vitello */
    { 0x794CB30Cu, QNAV_VCLS_BIKE        , 0u, 0u }, /* Esskey */
    { 0x79D10781u, QNAV_VCLS_LOWRIDER    , 0u, 0u },
    { 0x7A61B330u, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* '97 Benson */
    { 0x7A73E6EAu, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0x7B053F0Au, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0x7B889598u, QNAV_VCLS_HOTROD      , 0u, 0u },
    { 0x7B8AB45Fu, QNAV_VCLS_SPORTS      , 0u, 0u }, /* Carbonizzare */
    { 0x7BAD172Au, QNAV_VCLS_STOCK_CAR   , 0u, 0u },
    { 0x7C0D5FBDu, QNAV_VCLS_OTHER       , 0u, 0u }, /* 700 GT */
    { 0x7D7C88C0u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Sea Enchantress */
    { 0x7EAAC5F4u, QNAV_VCLS_SEDAN       , 0u, 0u }, /* '92 Grouse */
    { 0x7EEB6CE1u, QNAV_VCLS_THROWBACK   , 0u, 0u },
    { 0x7FF6B297u, QNAV_VCLS_RACE_BIKE   , 0u, 0u },
    { 0x810369E2u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Dump */
    { 0x811407E3u, QNAV_VCLS_CHOPPER     , 0u, 0u },
    { 0x81634188u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '77 Manana */
    { 0x817AFAADu, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '69 Gauntlet Custom */
    { 0x81E38F7Fu, QNAV_VCLS_BIKE        , 0u, 0u }, /* Avarus */
    { 0x82641850u, QNAV_VCLS_CHOPPER     , 0u, 0u },
    { 0x8300A562u, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0x831A21D5u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '77 Phoenix */
    { 0x8367F319u, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0x836BA642u, QNAV_VCLS_RACE_BIKE   , 0u, 0u },
    { 0x843B73DEu, QNAV_VCLS_OTHER       , 0u, 0u }, /* '99 Fieldmaster */
    { 0x84718D34u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Dashound */
    { 0x865B7F60u, QNAV_VCLS_OTHER       , 0u, 0u },
    { 0x867E1133u, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0x875550CEu, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* Shuttle */
    { 0x8777EE43u, QNAV_VCLS_COUPE       , 0u, 0u },
    { 0x881B4B5Au, QNAV_VCLS_OTHER       , 0u, 0u }, /* SuperVolito */
    { 0x898ECCEAu, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* Boxville */
    { 0x8A6354B8u, QNAV_VCLS_SEDAN       , 0u, 0u }, /* '20 Impaler */
    { 0x8A7C7AC3u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Ragno */
    { 0x8C0B8052u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Mallard */
    { 0x8C308D16u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Nepa */
    { 0x8CF5CAE1u, QNAV_VCLS_COUPE       , 0u, 0u }, /* Windsor Drop */
    { 0x8E08EC82u, QNAV_VCLS_OFFROAD     , 0u, 0u }, /* Wastelander */
    { 0x8E6971D3u, QNAV_VCLS_OTHER       , 0u, 0u }, /* 015A */
    { 0x8EF5E388u, QNAV_VCLS_PICKUP      , 0u, 0u }, /* Yosemite 1500 */
    { 0x8F842006u, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0x9129D639u, QNAV_VCLS_STOCK_CAR   , 0u, 0u },
    { 0x91CA96EEu, QNAV_VCLS_SPORTS      , 1u, 0u }, /* Neon */
    { 0x920016F1u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Volatus */
    { 0x928C8BBCu, QNAV_VCLS_OTHER       , 0u, 0u }, /* L20S */
    { 0x94C11633u, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0x9628879Cu, QNAV_VCLS_SUV         , 0u, 0u }, /* Granger */
    { 0x97E55D11u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Mammatus */
    { 0x98F65A5Eu, QNAV_VCLS_SPORTS      , 0u, 0u }, /* Coquette D10 */
    { 0x9A0DC77Fu, QNAV_VCLS_OTHER       , 0u, 0u }, /* Seacab */
    { 0x9A5B1DCCu, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* Rubble */
    { 0x9C46D824u, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* MB2-10 */
    { 0x9C669788u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Double-T */
    { 0x9D0450CAu, QNAV_VCLS_OTHER       , 0u, 0u }, /* Maverick */
    { 0x9DAF7626u, QNAV_VCLS_HOTROD      , 0u, 0u },
    { 0x9DDD0A6Eu, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0xA09E15FDu, QNAV_VCLS_OTHER       , 0u, 0u }, /* Valkyrie */
    { 0xA1613B42u, QNAV_VCLS_STOCK_CAR   , 0u, 0u },
    { 0xA3C0B63Cu, QNAV_VCLS_DONK        , 0u, 0u },
    { 0xA42FC3A5u, QNAV_VCLS_COUPE       , 0u, 0u },
    { 0xA4A4E453u, QNAV_VCLS_PICKUP      , 0u, 0u }, /* Riata */
    { 0xA4D99B7Du, QNAV_VCLS_SEDAN       , 1u, 0u }, /* Raiden */
    { 0xA5325278u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Manchez */
    { 0xA63B5647u, QNAV_VCLS_OTHER       , 0u, 0u }, /* B3000 Excavator */
    { 0xA6A7128Au, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '68 Stallion */
    { 0xA774B5A6u, QNAV_VCLS_SPORTS      , 0u, 0u }, /* Schafter V12 */
    { 0xA7EDE74Du, QNAV_VCLS_SEDAN       , 0u, 0u }, /* '98 Stanier */
    { 0xA91F52D1u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Nimbe */
    { 0xA9CD7AA5u, QNAV_VCLS_UNKNOWN     , 1u, 0u },
    { 0xAA8E730Du, QNAV_VCLS_OTHER       , 0u, 0u }, /* Torlan */
    { 0xAAE49679u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Crake */
    { 0xAB092C04u, QNAV_VCLS_PICKUP      , 0u, 0u }, /* '95 Bison 900 */
    { 0xABDC7B7Bu, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0xAC33179Cu, QNAV_VCLS_SUPER       , 0u, 0u }, /* '96 Infernus */
    { 0xAE2CC02Au, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* Vivanite */
    { 0xAE679517u, QNAV_VCLS_VAN_TRUCK   , 0u, 0u },
    { 0xAF71F266u, QNAV_VCLS_OTHER       , 0u, 0u },
    { 0xAFBB2CA4u, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* '98 Burrito */
    { 0xAFCA1A4Fu, QNAV_VCLS_BIKE        , 0u, 0u }, /* Aphid */
    { 0xB12314E0u, QNAV_VCLS_OTHER       , 0u, 0u }, /* '80 Yankee */
    { 0xB16E0DE6u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Boomazoom */
    { 0xB2CF7250u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Nimbus */
    { 0xB39B0AE6u, QNAV_VCLS_OTHER       , 0u, 0u }, /* P-996 LAZER */
    { 0xB59FFDA0u, QNAV_VCLS_UNKNOWN     , 1u, 0u },
    { 0xB5D306A4u, QNAV_VCLS_SEDAN       , 0u, 0u }, /* Tailgater S */
    { 0xB5E2A933u, QNAV_VCLS_LOWRIDER    , 0u, 0u },
    { 0xB66EAD61u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Azure */
    { 0xB79C1BF5u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Shamal */
    { 0xB7F4EB23u, QNAV_VCLS_DONK        , 0u, 0u },
    { 0xB802DD46u, QNAV_VCLS_PICKUP      , 0u, 0u }, /* '84 Rebel */
    { 0xB822A1AAu, QNAV_VCLS_OTHER       , 0u, 0u }, /* Police Riot */
    { 0xB8530947u, QNAV_VCLS_HOTROD      , 0u, 0u },
    { 0xB8E2AE18u, QNAV_VCLS_COUPE       , 0u, 0u }, /* APOC */
    { 0xB98738F8u, QNAV_VCLS_SEDAN       , 0u, 0u }, /* Animus */
    { 0xB9AB1496u, QNAV_VCLS_PICKUP      , 0u, 0u }, /* '70 Reclaimer */
    { 0xBA1A380Du, QNAV_VCLS_OTHER       , 0u, 0u }, /* L35P */
    { 0xBA5334ACu, QNAV_VCLS_SUV         , 0u, 0u }, /* Toros */
    { 0xBB6B404Fu, QNAV_VCLS_SEDAN       , 0u, 0u }, /* Primo */
    { 0xBB78956Au, QNAV_VCLS_SUPER       , 0u, 0u }, /* Itali RSX */
    { 0xBDFEA41Au, QNAV_VCLS_OTHER       , 0u, 0u }, /* Tao */
    { 0xBF432176u, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0xC1642D0Eu, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0xC189E231u, QNAV_VCLS_SPORTS      , 0u, 0u }, /* '88 Comet */
    { 0xC1C2B33Au, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0xC1CE1183u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Marquis */
    { 0xC1E908D2u, QNAV_VCLS_SPORTS      , 0u, 0u }, /* Banshee */
    { 0xC29F8F4Eu, QNAV_VCLS_SUV         , 0u, 0u },
    { 0xC50E1FDCu, QNAV_VCLS_OTHER       , 0u, 0u }, /* Yakuruna */
    { 0xC5541DCFu, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0xC55A915Du, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0xC5C83D4Du, QNAV_VCLS_DONK        , 0u, 0u },
    { 0xC80B936Bu, QNAV_VCLS_LOWRIDER    , 0u, 0u },
    { 0xC91A1358u, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0xCA495705u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Dodo */
    { 0xCA7BC3D0u, QNAV_VCLS_OTHER       , 0u, 0u },
    { 0xCB84DF29u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '70 Ganado */
    { 0xCC891FEBu, QNAV_VCLS_SEDAN       , 0u, 0u }, /* '61 Sungrazer */
    { 0xCC8A305Cu, QNAV_VCLS_SUV         , 0u, 0u }, /* Baller ST-D */
    { 0xCD3A5D4Bu, QNAV_VCLS_OTHER       , 0u, 0u },
    { 0xCD935EF9u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Ripley */
    { 0xCE0B9F22u, QNAV_VCLS_SUV         , 0u, 0u }, /* Landstalker XL */
    { 0xCF37BCC3u, QNAV_VCLS_SUV         , 0u, 0u },
    { 0xCFB3870Cu, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* Speedo */
    { 0xCFF986EBu, QNAV_VCLS_SEDAN       , 0u, 0u }, /* Schafter S */
    { 0xD09E6BCDu, QNAV_VCLS_OTHER       , 0u, 0u }, /* Ambulance */
    { 0xD2389392u, QNAV_VCLS_SUV         , 0u, 0u }, /* Dorado */
    { 0xD3BE5F0Cu, QNAV_VCLS_COUPE       , 0u, 0u }, /* '97 Penumbra FF */
    { 0xD3D366B1u, QNAV_VCLS_SEDAN       , 0u, 0u }, /* Asterope GZ */
    { 0xD4AE63D9u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Sea Sparrow */
    { 0xD4E77E1Fu, QNAV_VCLS_STOCK_CAR   , 0u, 0u },
    { 0xD7278283u, QNAV_VCLS_SEDAN       , 0u, 0u }, /* '85 Emperor */
    { 0xD756460Cu, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '65 Buccaneer */
    { 0xD757D97Du, QNAV_VCLS_SUPER       , 0u, 0u },
    { 0xD77E5276u, QNAV_VCLS_SUV         , 0u, 0u }, /* Rebla GTS */
    { 0xD7C7B446u, QNAV_VCLS_SUV         , 0u, 0u },
    { 0xD80F4A44u, QNAV_VCLS_OTHER       , 0u, 0u }, /* '92 Patriot */
    { 0xD88841ABu, QNAV_VCLS_OTHER       , 0u, 0u }, /* Streamer 216-C */
    { 0xDCBE2E3Fu, QNAV_VCLS_SEDAN       , 0u, 0u }, /* '85 Woodland */
    { 0xDCC88D7Bu, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0xDDC0337Eu, QNAV_VCLS_PICKUP      , 0u, 0u }, /* Sandking XL */
    { 0xDE05FB87u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Zombie Bobber */
    { 0xDE08B098u, QNAV_VCLS_RACE_BIKE   , 0u, 0u },
    { 0xDE18C1DBu, QNAV_VCLS_RACE_BIKE   , 0u, 0u },
    { 0xDFF0594Cu, QNAV_VCLS_OTHER       , 1u, 0u }, /* '82 Caddy */
    { 0xE0011FC7u, QNAV_VCLS_OFFROAD     , 0u, 0u }, /* '67 Dominator Buggy */
    { 0xE1A4F886u, QNAV_VCLS_OTHER       , 0u, 0u },
    { 0xE1B7C320u, QNAV_VCLS_SUV         , 0u, 0u },
    { 0xE1FF54ECu, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0xE2234987u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '65 Dominator */
    { 0xE3229CE3u, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0xE36B87A2u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Sedna */
    { 0xE3788BB1u, QNAV_VCLS_SEDAN       , 0u, 0u }, /* '95 Impaler SZ */
    { 0xE37CF089u, QNAV_VCLS_UNKNOWN     , 1u, 0u },
    { 0xE43C11E5u, QNAV_VCLS_COUPE       , 0u, 0u }, /* FR36 */
    { 0xE45B9E4Du, QNAV_VCLS_RACE_BIKE   , 0u, 0u },
    { 0xE54C8BCFu, QNAV_VCLS_OTHER       , 0u, 0u }, /* Airboat 09 */
    { 0xE550775Bu, QNAV_VCLS_COUPE       , 0u, 0u }, /* Paragon */
    { 0xE593F7E3u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Kayak */
    { 0xE5B3ACA1u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* Dominator GT */
    { 0xE5BA6858u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Street Blazer */
    { 0xE8EE6CE3u, QNAV_VCLS_SUV         , 0u, 0u }, /* Allander */
    { 0xE911179Bu, QNAV_VCLS_HOTROD      , 0u, 0u },
    { 0xE9805550u, QNAV_VCLS_COUPE       , 0u, 0u }, /* Penumbra */
    { 0xEA6A047Fu, QNAV_VCLS_SUV         , 0u, 0u }, /* '95 Hellion */
    { 0xEBC24DF2u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Swift */
    { 0xEC6DD54Au, QNAV_VCLS_OTHER       , 0u, 0u },
    { 0xED7EADA4u, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* Sojourn */
    { 0xEDB3AEBDu, QNAV_VCLS_SEDAN       , 0u, 0u }, /* Greta */
    { 0xEDD516C6u, QNAV_VCLS_SEDAN       , 0u, 0u }, /* '07 Buffalo */
    { 0xEE05B1A1u, QNAV_VCLS_RACE_BIKE   , 0u, 0u },
    { 0xF0E46AEEu, QNAV_VCLS_OTHER       , 0u, 0u }, /* Garda */
    { 0xF1508669u, QNAV_VCLS_HOTROD      , 0u, 0u },
    { 0xF219AF13u, QNAV_VCLS_OTHER       , 0u, 0u }, /* Rhode */
    { 0xF26CEFF9u, QNAV_VCLS_COUPE       , 0u, 0u }, /* '82 Ruiner */
    { 0xF38C4245u, QNAV_VCLS_SEDAN       , 0u, 0u }, /* Jugular */
    { 0xF3A5F200u, QNAV_VCLS_PICKUP      , 0u, 0u }, /* Caracara 4x4 */
    { 0xF4E1AA15u, QNAV_VCLS_BIKE        , 0u, 0u }, /* Scorcher */
    { 0xF55D2F7Au, QNAV_VCLS_SEDAN       , 0u, 0u }, /* '80 Impaler */
    { 0xF55DB7A2u, QNAV_VCLS_STOCK_CAR   , 0u, 0u },
    { 0xF57463BBu, QNAV_VCLS_OTHER       , 0u, 0u }, /* Bus */
    { 0xF631D500u, QNAV_VCLS_CHOPPER     , 0u, 0u },
    { 0xF6A84189u, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0xF8C2E0E7u, QNAV_VCLS_SUV         , 0u, 0u }, /* Kamacho */
    { 0xF8D48E7Au, QNAV_VCLS_VAN_TRUCK   , 0u, 0u }, /* '78 Journey */
    { 0xFA9D4065u, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '59 Devanity */
    { 0xFBC312FDu, QNAV_VCLS_OFFROAD     , 0u, 0u },
    { 0xFC878C91u, QNAV_VCLS_SPORTS      , 0u, 0u },
    { 0xFCFCB68Bu, QNAV_VCLS_OTHER       , 0u, 0u }, /* Cargobob */
    { 0xFD08FDF5u, QNAV_VCLS_CHOPPER     , 0u, 0u },
    { 0xFD128DFDu, QNAV_VCLS_MUSCLE      , 0u, 0u }, /* '74 Vamos */
    { 0xFDAEBF27u, QNAV_VCLS_SUV         , 0u, 0u }, /* Aleutian */
    { 0xFDC63D86u, QNAV_VCLS_STREET_RACER, 0u, 0u },
    { 0xFE77EAE6u, QNAV_VCLS_SEDAN       , 0u, 0u },
    { 0xFEFD644Fu, QNAV_VCLS_PICKUP      , 0u, 0u }, /* Bison */
    { 0xFF2CD77Bu, QNAV_VCLS_SEDAN       , 0u, 0u }, /* Bogan */
    { 0xFFF5C79Au, QNAV_VCLS_OFFROAD     , 0u, 0u },
};

#define QNAV_VEH_DB_COUNT (sizeof(QNAV_VEH_DB) / sizeof(QNAV_VEH_DB[0]))

static inline const struct qnav_veh_entry *qnav_veh_lookup(uint32_t model_hash) {
    size_t lo = 0, hi = QNAV_VEH_DB_COUNT;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2u;
        uint32_t cur = QNAV_VEH_DB[mid].model_hash;
        if (cur == model_hash) return &QNAV_VEH_DB[mid];
        if (cur < model_hash) lo = mid + 1u;
        else hi = mid;
    }
    return NULL;
}

static inline const char *qnav_veh_class_name(uint8_t cls) {
    switch (cls) {
        case QNAV_VCLS_MUSCLE:       return "Muscle";
        case QNAV_VCLS_SUPER:        return "Super";
        case QNAV_VCLS_SPORTS:       return "Sports";
        case QNAV_VCLS_STREET_RACER: return "StreetRacer";
        case QNAV_VCLS_STOCK_CAR:    return "StockCar";
        case QNAV_VCLS_COUPE:        return "Coupe";
        case QNAV_VCLS_SEDAN:        return "Sedan";
        case QNAV_VCLS_DONK:         return "Donk";
        case QNAV_VCLS_LOWRIDER:     return "Lowrider";
        case QNAV_VCLS_HOTROD:       return "HotRod";
        case QNAV_VCLS_THROWBACK:    return "Throwback";
        case QNAV_VCLS_OFFROAD:      return "OffRoad";
        case QNAV_VCLS_PICKUP:       return "Pickup";
        case QNAV_VCLS_SUV:          return "SUV";
        case QNAV_VCLS_VAN_TRUCK:    return "VanTruck";
        case QNAV_VCLS_BIKE:         return "Bike";
        case QNAV_VCLS_CHOPPER:      return "Chopper";
        case QNAV_VCLS_RACE_BIKE:    return "RaceBike";
        case QNAV_VCLS_OTHER:        return "Other";
        default:                     return "Unknown";
    }
}

/* GTA VI specialty mod shop style hashes mapped from vehicle class. */
static inline int qnav_style_matches_veh_specialty(uint32_t style, uint8_t cls) {
    switch (cls) {
        case QNAV_VCLS_MUSCLE:
            return style == 0x7AC08618u || style == 0xEC0FFCD0u; /* Capri Classic, Stockyard Speedshop */
        case QNAV_VCLS_HOTROD:
            return style == 0xEC0FFCD0u || style == 0x7AC08618u; /* Stockyard Speedshop, Capri Classic */
        case QNAV_VCLS_DONK:
            return style == 0x38BDCA70u; /* Rideout Customs */
        case QNAV_VCLS_LOWRIDER:
            return style == 0xC5CA9293u; /* Lowballers Customs */
        case QNAV_VCLS_SUPER:
            return style == 0x19352B37u || style == 0x483BBFABu; /* Euroform Automotive, Whisler Motorsport */
        case QNAV_VCLS_SPORTS:
        case QNAV_VCLS_STREET_RACER:
            return style == 0xBE6BE285u || style == 0x483BBFABu || style == 0x19352B37u; /* Vice Auto, Whisler, Euroform */
        case QNAV_VCLS_STOCK_CAR:
            return style == 0x483BBFABu; /* Whisler Motorsport */
        case QNAV_VCLS_THROWBACK:
            return style == 0x81D65F88u; /* Coastal Auto Care */
        case QNAV_VCLS_COUPE:
            return style == 0xBE6BE285u || style == 0x81D65F88u || style == 0x19352B37u; /* Vice Auto, Coastal, Euroform */
        case QNAV_VCLS_SEDAN:
            return style == 0x38BDCA70u || style == 0xC5CA9293u || style == 0x6E0C16BBu || style == 0x81D65F88u;
        case QNAV_VCLS_OFFROAD:
        case QNAV_VCLS_PICKUP:
        case QNAV_VCLS_SUV:
            return style == 0x0F7779E7u; /* Wasteland Off-Road / One-Eyed Willie's */
        case QNAV_VCLS_VAN_TRUCK:
            return style == 0x6E0C16BBu || style == 0x0F7779E7u; /* Vice Vinyl, Wasteland Off-Road */
        case QNAV_VCLS_CHOPPER:
            return style == 0x0C5C458Bu; /* Ledford Motorcycle Workshop */
        case QNAV_VCLS_RACE_BIKE:
            return style == 0x5BCF0523u || style == 0x35DC6183u || style == 0x0C5C458Bu; /* Two Wheel Fury, Ledford */
        case QNAV_VCLS_BIKE:
            return style == 0x0C5C458Bu || style == 0x4FDC4A20u || style == 0x5BCF0523u || style == 0x35DC6183u;
        default:
            return 0;
    }
}
