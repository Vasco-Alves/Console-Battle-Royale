#include <doctest/doctest.h>

#include <memory>
#include <string>

#include "TestHelpers.hpp"
#include "core/GameConfig.hpp"
#include "entities/Character.hpp"
#include "items/factories/ArmorFactory.hpp"
#include "items/factories/ConsumableFactory.hpp"
#include "items/factories/WeaponFactory.hpp"

using namespace TestHelpers;

namespace {
	constexpr PlayerClass WARRIOR = PlayerClass::WARRIOR;
	constexpr PlayerClass ASSASSIN = PlayerClass::ASSASSIN;
	constexpr PlayerClass RANGER = PlayerClass::RANGER;

	std::unique_ptr<Consumable> Potion() {
		return ConsumableFactory::CreateConsumable(ConsumableType::HEALTH_POTION, nullptr);
	}
}

TEST_SUITE("Character") {
	TEST_CASE("each class starts with its configured stats") {
		namespace C = GameConfig;
		struct Expected {
			PlayerClass playerClass;
			const char* name;
			int hp, atk, def, range;
		};
		const Expected classes[] = {
			{ WARRIOR, "Warrior", C::Warrior::MAX_HP, C::Warrior::BASE_ATK, C::Warrior::BASE_DEF, C::Warrior::BASE_RANGE },
			{ ASSASSIN, "Assassin", C::Assassin::MAX_HP, C::Assassin::BASE_ATK, C::Assassin::BASE_DEF, C::Assassin::BASE_RANGE },
			{ RANGER, "Ranger", C::Ranger::MAX_HP, C::Ranger::BASE_ATK, C::Ranger::BASE_DEF, C::Ranger::BASE_RANGE },
		};

		for (const Expected& e : classes) {
			CAPTURE(e.name);
			auto ch = MakeCharacter(e.playerClass);
			CHECK(ch->GetClass() == e.playerClass);
			CHECK(std::string(ch->GetClassName()) == e.name);
			CHECK(ch->GetHP() == e.hp);
			CHECK(ch->GetMaxHP() == e.hp);
			CHECK(ch->GetAttack() == e.atk);
			CHECK(ch->GetDefense() == e.def);
			CHECK(ch->GetRange() == e.range);
			CHECK(ch->GetAbilityCount() == 2);
			CHECK(ch->GetInventorySize() == C::INVENTORY_SLOTS);
			CHECK(ch->GetWeapon() == nullptr);
			CHECK(ch->GetArmor() == nullptr);
		}
	}

	TEST_CASE("damage is reduced by defense but always deals at least 1") {
		auto warrior = MakeCharacter(WARRIOR);	// DEF 4
		CHECK(warrior->TakeDamage(10) == 6);
		CHECK(warrior->TakeDamage(3) == 1);
		CHECK(warrior->GetHP() == 93);
	}

	TEST_CASE("health stays between 0 and the maximum") {
		auto ch = MakeCharacter(ASSASSIN);	// 70 HP
		ch->Heal(50);
		CHECK(ch->GetHP() == 70);

		ch->TakeDirectDamage(30);
		CHECK(ch->GetHP() == 40);
		CHECK(ch->IsAlive());

		ch->Heal(100);
		CHECK(ch->GetHP() == 70);

		ch->TakeDirectDamage(500);
		CHECK(ch->GetHP() == 0);
		CHECK_FALSE(ch->IsAlive());
	}

	TEST_CASE("weapons are equipped and only replaced by better ones") {
		auto ch = MakeCharacter(WARRIOR);	// ATK 6
		CHECK(ch->TryPickUpWeapon(WeaponFactory::CreateWeapon(WeaponType::IRONSWORD)) == "Hero found Iron Sword!");
		CHECK(ch->GetAttack() == 12);

		SUBCASE("a better weapon replaces it") {
			CHECK(ch->TryPickUpWeapon(WeaponFactory::CreateWeapon(WeaponType::STEELSWORD)) == "Hero upgraded to Steel Sword (Atk +9)!");
			CHECK(ch->GetWeapon()->GetName() == "Steel Sword");
			CHECK(ch->GetAttack() == 15);
		}
		SUBCASE("a worse weapon is left behind") {
			CHECK(ch->TryPickUpWeapon(WeaponFactory::CreateWeapon(WeaponType::WOODSWORD)) == "Hero found Wood Sword but left it (worse stats).");
			CHECK(ch->GetWeapon()->GetName() == "Iron Sword");
			CHECK(ch->GetAttack() == 12);
		}
	}

	TEST_CASE("bows add attack and range") {
		auto ranger = MakeCharacter(RANGER);	// ATK 5, RANGE 3
		ranger->EquipWeapon(WeaponFactory::CreateWeapon(WeaponType::RECURVEBOW));
		CHECK(ranger->GetAttack() == 12);
		CHECK(ranger->GetRange() == 6);
	}

	TEST_CASE("armor adds defense and is only replaced by better armor") {
		auto ch = MakeCharacter(WARRIOR);	// DEF 4
		CHECK(ch->TryPickUpArmor(ArmorFactory::CreateArmor(ArmorType::CHAINMAIL)) == "Hero found Chainmail Armor!");
		CHECK(ch->GetDefense() == 8);

		CHECK(ch->TryPickUpArmor(ArmorFactory::CreateArmor(ArmorType::LEATHER)) == "Hero found Leather Armor but left it (worse stats).");
		CHECK(ch->GetDefense() == 8);

		CHECK(ch->TryPickUpArmor(ArmorFactory::CreateArmor(ArmorType::PLATE)) == "Hero upgraded to Plate Armor (Def +6)!");
		CHECK(ch->GetDefense() == 10);
	}

	TEST_CASE("consumables") {
		auto ch = MakeCharacter(WARRIOR);	// 100 HP

		SUBCASE("a potion found at full health goes to the inventory") {
			CHECK(ch->TryPickUpConsumable(Potion()) == "Hero picked up Health Potion.");
			REQUIRE(ch->GetConsumable(0) != nullptr);
			CHECK(ch->GetConsumable(0)->GetName() == "Health Potion");
		}
		SUBCASE("a potion found while hurt is drunk at once") {
			ch->TakeDirectDamage(40);
			CHECK(ch->TryPickUpConsumable(Potion()) == "Hero found and used Health Potion!");
			CHECK(ch->GetHP() == 60 + GameConfig::Items::HEALTH_POTION_HEAL);
			CHECK(ch->GetConsumable(0) == nullptr);
		}
		SUBCASE("a full inventory refuses new items") {
			for (int i = 0; i < GameConfig::INVENTORY_SLOTS; ++i)
				ch->TryPickUpConsumable(Potion());
			CHECK(ch->TryPickUpConsumable(Potion()) == "Hero found Health Potion but the inventory is full!");
		}
		SUBCASE("using an item frees its slot") {
			ch->TryPickUpConsumable(Potion());
			ch->TakeDirectDamage(40);
			CHECK(ch->TryUseConsumable(0) == "Hero used Health Potion!");
			CHECK(ch->GetHP() == 60 + GameConfig::Items::HEALTH_POTION_HEAL);
			CHECK(ch->GetConsumable(0) == nullptr);
			CHECK(ch->TryUseConsumable(0) == "Invalid consumable slot.");
			CHECK(ch->TryUseConsumable(-1) == "Invalid consumable slot.");
		}
	}

	TEST_CASE("status effects") {
		auto ch = MakeCharacter(WARRIOR);	// 100 HP, ATK 6, DEF 4

		SUBCASE("re-applying an effect keeps the longer duration and the higher power") {
			ch->AddEffect({ EffectType::POISON, 2, 5, "Poison" });
			ch->AddEffect({ EffectType::POISON, 4, 3, "Poison" });
			REQUIRE(ch->GetEffects().size() == 1);
			CHECK(ch->GetEffects()[0].duration == 4);
			CHECK(ch->GetEffects()[0].power == 5);
		}
		SUBCASE("poison deals damage on each update until it wears off") {
			ch->AddEffect({ EffectType::POISON, 2, 5, "Poison" });
			ch->UpdateEffects();
			CHECK(ch->GetHP() == 95);
			CHECK(ch->HasStatus(EffectType::POISON));

			ch->UpdateEffects();
			CHECK(ch->GetHP() == 90);
			CHECK_FALSE(ch->HasStatus(EffectType::POISON));

			ch->UpdateEffects();
			CHECK(ch->GetHP() == 90);
		}
		SUBCASE("boosts raise attack and defense while they last") {
			ch->AddEffect({ EffectType::ATTACK_BOOST, 1, 3, "Rage" });
			ch->AddEffect({ EffectType::DEFENSE_BOOST, 1, 3, "Stone Skin" });
			CHECK(ch->GetAttack() == 9);
			CHECK(ch->GetDefense() == 7);

			ch->UpdateEffects();
			CHECK(ch->GetAttack() == 6);
			CHECK(ch->GetDefense() == 4);
			CHECK(ch->GetEffects().empty());
		}
	}
}

TEST_SUITE("Abilities") {
	TEST_CASE("each class has its two abilities") {
		struct Expected {
			PlayerClass playerClass;
			const char* first;
			const char* second;
		};
		const Expected classes[] = {
			{ WARRIOR, "Heavy Strike", "Battle Cry" },
			{ ASSASSIN, "Viper Strike", "Armor Piercer" },
			{ RANGER, "Double Shot", "Headshot" },
		};

		for (const Expected& e : classes) {
			auto ch = MakeCharacter(e.playerClass);
			CAPTURE(ch->GetClassName());
			REQUIRE(ch->GetAbilityCount() == 2);
			CHECK(ch->GetAbility(0)->GetName() == e.first);
			CHECK(ch->GetAbility(1)->GetName() == e.second);
			CHECK(ch->GetAbility(0)->IsReady());
			CHECK(ch->GetAbility(1)->IsReady());
		}
	}

	TEST_CASE("only Battle Cry works without a target") {
		for (PlayerClass playerClass : { WARRIOR, ASSASSIN, RANGER }) {
			auto ch = MakeCharacter(playerClass);
			for (int i = 0; i < ch->GetAbilityCount(); ++i) {
				const Ability* ability = ch->GetAbility(i);
				CAPTURE(ability->GetName());
				CHECK(ability->RequiresTarget() == (ability->GetName() != "Battle Cry"));
			}
		}
	}

	TEST_CASE("an invalid ability slot is reported") {
		auto ch = MakeCharacter(WARRIOR);
		CHECK(ch->GetAbility(2) == nullptr);
		CHECK(ch->GetAbility(-1) == nullptr);
		CHECK(ch->TryUseAbility(5, nullptr) == "Invalid ability slot.");
	}

	TEST_CASE("using an ability starts its cooldown") {
		auto warrior = MakeCharacter(WARRIOR);
		auto target = MakeCharacter(ASSASSIN);
		const Ability* heavyStrike = warrior->GetAbility(0);

		warrior->TryUseAbility(0, target.get());
		CHECK_FALSE(heavyStrike->IsReady());
		CHECK(heavyStrike->GetCooldown() == 4);

		const int hpAfterFirstHit = target->GetHP();
		CHECK(warrior->TryUseAbility(0, target.get()) == "Heavy Strike is on cooldown (4 turns left).");
		CHECK(target->GetHP() == hpAfterFirstHit);

		for (int turn = 0; turn < 4; ++turn)
			warrior->UpdateAbilities();
		CHECK(heavyStrike->IsReady());
	}

	TEST_CASE("Heavy Strike deals 150% of attack") {
		auto warrior = MakeCharacter(WARRIOR);
		auto target = MakeCharacter(ASSASSIN);
		warrior->TryUseAbility(0, target.get());
		CHECK(target->GetHP() == 70 - 8);	// 150% de ATK 6 = 9, - DEF 1
	}

	TEST_CASE("Battle Cry raises attack and defense for 3 turns") {
		auto warrior = MakeCharacter(WARRIOR);
		warrior->TryUseAbility(1, nullptr);
		CHECK(warrior->GetAttack() == 9);
		CHECK(warrior->GetDefense() == 7);

		for (int turn = 0; turn < 3; ++turn)
			warrior->UpdateEffects();
		CHECK(warrior->GetAttack() == 6);
		CHECK(warrior->GetDefense() == 4);
	}

	TEST_CASE("Viper Strike hits and poisons") {
		auto assassin = MakeCharacter(ASSASSIN);
		auto target = MakeCharacter(WARRIOR);
		assassin->TryUseAbility(0, target.get());
		CHECK(target->GetHP() == 100 - 6);	// ATK 10 - DEF 4
		REQUIRE(target->HasStatus(EffectType::POISON));
		CHECK(target->GetEffects()[0].power == 5);
		CHECK(target->GetEffects()[0].duration == 3);
	}

	TEST_CASE("Armor Piercer ignores defense") {
		auto assassin = MakeCharacter(ASSASSIN);
		auto target = MakeCharacter(WARRIOR);
		target->EquipArmor(ArmorFactory::CreateArmor(ArmorType::PLATE));
		assassin->TryUseAbility(1, target.get());
		CHECK(target->GetHP() == 100 - 15);
	}

	TEST_CASE("Double Shot hits twice at 70% attack") {
		auto ranger = MakeCharacter(RANGER);
		auto target = MakeCharacter(ASSASSIN);
		ranger->TryUseAbility(0, target.get());
		CHECK(target->GetHP() == 70 - 4);	// 2 flechas de 70% de ATK 5 = 3, - DEF 1
	}

	TEST_CASE("Headshot deals 150% of attack and adds range") {
		auto ranger = MakeCharacter(RANGER);
		auto target = MakeCharacter(ASSASSIN);
		CHECK(ranger->GetAbility(1)->GetRangeBonus() == 3);
		ranger->TryUseAbility(1, target.get());
		CHECK(target->GetHP() == 70 - 6);	// 150% de ATK 5 = 7, - DEF 1
	}
}
