#include <iostream>
#include <memory>
#include <vector>
#include "game.h"


void setup();

int main() {

	Game::initSetup();
	setup();
	Game::initGame();

	return 0;
}


void setup() {

	auto sword = make_shared<Weapon>("Sword", "A knight's blade.", 5, SLASHING, 0);
	auto plateArmor = make_shared<Armor>("Plate Armor", "Heavy armor of thick metal plating.", 4, -3);
	auto keepsake = make_shared<Item>("Keepsake", "An old locket from a time long past.");

	auto knight = make_shared<Character>(
		"Knight1",
		"Old Knight",
		40,
		vector<shared_ptr<Item>>{ sword, plateArmor, keepsake },
		sword,
		plateArmor,
		3,
		30
	);

	knight->setInitDesc("A towering knight in heavy armor leans against a nearby wall.");

	vector<shared_ptr<Item>> boxInventory{ sword, sword, plateArmor };
	auto box = make_shared<Box>("box1", "Wooden Box", boxInventory);

	Game::addRoom("Start", 0, 0, "You are in an empty room.");
	Game::spawnActor("Start", knight);
	Game::spawnActor("Start", box);

	auto pennies = make_shared<Item>("pile of pennies", "It is simply a pile of copper coins.");
	Game::spawnItem("Start", pennies);

	auto bomb = make_shared<Support>("Bomb", "An explosive device.", ATTACK, 20);
	auto potion = make_shared<Support>("Potion", "A healing potion.", HEAL, 5);

	auto chest = make_shared<Box>(
		"Chest1",
		"Wooden box",
		vector<shared_ptr<Item>>{ potion, bomb }
	);
	Game::spawnActor("Start", chest);

}
