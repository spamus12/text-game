#include "game.h"
#include <cctype>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include "actor.h"
#include "item.h"


// Define game action function type
using CommandFunc = function<void(const string&)>;


/* Command functions */

// Process the player input and execute the command
void Game::processCommand(const string& command) {

    // An array of useless filler words
    const string badWords[8] { "the", "a", "to", "at" };

    // Split the command into a vector of lowercase words
    stringstream ss(command);
    string word;
    vector<string> words;

    while (getline(ss, word, ' ')) {

        // Check if the word is a filler word
        if (find(begin(badWords), end(badWords), word) != end(badWords))
            continue;

        // Add it to the vector of words
        words.push_back(word);
    }

    // Determine the action and target
    string action{""};
    string target{""};

    // Detect an empty command
    if (words.size() == 0) {
        return;
    }

    // The action should be the first word
    // If it's a synonym, then normalize it
    action = normAction(words[0]);


    /* SPECIFIC CASES */

    // If the target is 'look', then check the next word
    // If the next word is 'at', then remove it and move on
    // If the next word is 'in', then remove it and set the action to 'search'
    if (action == "look") {
        if (words[1] == "at") 
            words.erase(words.begin() + 1);
        else if (words[1] == "in") {
            action = "search";
            words.erase(words.begin() + 1);
        }
    }


    // The rest of the statement should be the target
    for (int i = 1; i < words.size(); i++)
        target += words[i] + ' ';
    if(!target.empty())
        target.pop_back();

    // Call the appropriate function
    if (commandMap.find(action) != commandMap.end())
        commandMap[action](target);
    else
        cout << "I don't know what you mean by '" << action << ".'" << endl;;

}

// Check if the passed action is a synonym
string Game::normAction(const string& action) {

    // Search the map
    auto it = actionSyns.find(action);
    if (it != actionSyns.end()) {
        return it->second;  // Return the primary action
    }
    return action;  // Either unrecognized or already a primary action

}


// Moves the player
map<char, Direction> dirs{};
void Game::handleGo(const string& target) {
    
    // Determine the direction
    dirs['n'] = NORTH;
    dirs['s'] = SOUTH;
    dirs['e'] = EAST;
    dirs['w'] = WEST;

    // Check it and move in it
    char d = target[0];
    if (dirs.find(d) != dirs.end())
        move(dirs[d]);
    else 
        cout << "Please input a direction." << endl;
    
}


// Takes an item from a room
void Game::handleTake(const string& target) {

    // If no target, then abort
    if (target == "") {
        cout << "Take what?" << endl;
        return;
    }
    
    // Get a pointer to the current room
    Room* room = getRoomPtr();

    // Try to find the specified item
    shared_ptr<Item> item = findItem(room, target);
    if (item == nullptr) {
        cout << "Could not find item '" << target << ".'" << endl;
        return;
    }

    // Give the item to the player
    cout << "You take the " << item->getName() << endl;
    player->give(item);

    // Remove the item from the room
    removeItem(room, item->getName());

}


// Examines an item or room
void Game::handleLook(const string& target) {

    // First, if the target is in a list of room-related words, then describe the room
    const string roomWords[8] { "around", "room" };
    if (target == "" || find(begin(roomWords), end(roomWords), target) != end(roomWords)) {
        look();
        return;
    }
    
    // Second, search the items in the room for the target
    // If it is found, then print its description
    Room* room = getRoomPtr();
    shared_ptr<Item> item = findItem(room, target);
    if (item != nullptr) {
        string desc = item->getDesc();
        cout << desc << endl;
        return;
    }

    // Finally, search the actors in the room for the target
    // If it is found, then print its description
    shared_ptr<Actor> actor = findActor<Actor>(room, target);
    if (actor != nullptr) {
        actor->examine();
        return;
    }

    // If we made it this far, then it doesn't exist
    cout << "I don't know what you mean by '" << target << ".'" << endl;

}


// Searches an inventory
void Game::handleSearch(const string& target) {
    
    // If no target, then abort
    if (target == "") {
        cout << "Search what?" << endl;
        return;
    }

    // Types of inventories
    enum TargetType {
        BODY,
        BOX
    };

    // Inventory data storage
    TargetType targetType{};
    string targetName{ "" };
    string targetID{};
    Inventory targetItems{};

    Room* room = getRoomPtr();
    // First, search for any bodies in the room
    shared_ptr<Body> body = findActor<Body>(room, target);
    if (body != nullptr) {
        targetType = BODY;
        targetName = body->getName();
        targetID = body->getID();
        targetItems = body->getInventory();
    }

    // Secondly, search for any boxes in the room
    // Run only if a body wasn't found
    if (body == nullptr) {
        shared_ptr<Box> box = findActor<Box>(room, target);
        if (box != nullptr) {
            targetType = BOX;
            targetName = box->getName();
            targetID = box->getID();
            targetItems = box->getInventory();
        }
    }

    // If nothing was found, then abort
    if (targetName == "") {
        cout << "I don't know what you mean by '" << target << ".'" << endl;
        return;
    }

    // If the inventory is empty, abort
    if (targetItems.size() == 0) {
        cout << "The " << targetName << " is empty." << endl;
        return;
    }

    // Once an inventory has been found, display its inventory
    cout << "You begin to search the " << targetName << "..." << endl;
    waitForSeconds(1);

    // Prompt the player to pick an item from the list. Then print the
    // inventory again and keep looping until the player cancels or
    // there are no items left.
    string choice{};
    while (targetItems.size() > 0) {

        // Print items
        for (shared_ptr<Item> item : targetItems) {
            cout << " - " << item->getName() << endl;
        }
        cout << endl;

        // Prompt player
        cout << "Choose an item to take or say 'back' to cancel." << endl;
        prompt(choice);

        // If choice is 'back', then return
        if (choice == "back") {
            return;
        }

        // Get a pointer to the item
        shared_ptr<Item> item = findItem(targetItems, choice);
        if (item == nullptr) {
            cout << "I don't know what you mean by '" << choice << ".'\n\nItems:" << endl;;
            continue;
        }

        // Take it from the original actor
        if (targetType == BODY) {
            shared_ptr<Body> actor = room->getActor<Body>(targetID);
            actor->take(item->getName());
            targetItems = actor->getInventory();
        } else {
            shared_ptr<Box> actor = room->getActor<Box>(targetID);
            actor->take(item->getName());
            targetItems = actor->getInventory();
        }

        // Give it to the player
        cout << "You take the " << item->getName() << "." << endl;
        player->give(item);

        // Prepare for the next loop
        if (targetItems.size() > 0)
            cout << "\nRemaining items:" << endl;

    }
    cout << "You back away from the " << targetName << "." << endl;
    cout << endl;

}

// Find an item in a room based on a specific query
shared_ptr<Item> Game::findItem(Room* room, const string& query) {
    // Go through and find one that contains the query
    for (int item = 0; item < room->items.size(); item++) {
        string itemName = room->items[item]->getName();
        lowercase(itemName);
        if (itemName.find(query) != string::npos) {
            return room->items[item];
        }
    }
    return nullptr;

}
// Find an item in an inventory based on a specific query
shared_ptr<Item> Game::findItem(Inventory inventory, const string& query) {
    // Go through and find one that contains the query
    for (int item = 0; item < inventory.size(); item++) {
        string itemName = inventory[item]->getName();
        lowercase(itemName);
        if (itemName.find(query) != string::npos) {
            return inventory[item];
        }
    }
    return nullptr;

}
