#include "../src/bst.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

// TODO change bst to adt by removing struct definition in bst.h and putting into bst.c
// TODO include bst.c instead of bst.h once SymbolData is adt
// TODO Make sure the code is DRY, currently lots of repeating code

static uint64_t lcg_state = 12345;

// Seed func to for lcg
static void lcg_srand(uint64_t seed){
	lcg_state = seed;
}

static uint32_t lcg_rand() {
	uint64_t a = 1103515245;
	uint64_t c = 12345;
	uint64_t m = 2147483648; // 2^31
	
	lcg_state = (a*lcg_state+c) % m;
	return (uint32_t)lcg_state;
}

static unsigned generate_random_key(char *key, size_t size){
	unsigned id = lcg_rand() % 500;
	snprintf(key, size, "k%03u", id);
	return id;
}
static int max(int a, int b){
	return (a > b) ? a : b;
}

static int count_nodes(const bst_node_t *tree){
	if(tree == NULL){
		return 0;
	}
	return 1 + count_nodes(tree->left) + count_nodes(tree->right);
}

static int count_key(const bst_node_t *tree, const char* key){

	if(tree == NULL)
		return 0;
	if(strcmp(tree->key,key) == 0)
		return 1 + count_key(tree->left, key) + count_key(tree->right, key);
	else
		return count_key(tree->left, key) + count_key(tree->right, key);
}


static bool invariant_helper(const bst_node_t *tree, const char* min_key, const char* max_key){
	if(tree == NULL){
		return true;
	}

	int left_height = (tree->left == NULL) ? 0 : tree->left->height;
	int right_height = (tree->right == NULL) ? 0 : tree->right->height;

	if(tree->height != 1 + max(left_height, right_height))
		return false;
	if((abs(left_height - right_height) > 1))
		return false;
	

	if((min_key != NULL && strcmp(tree->key, min_key) <= 0))
		return false;
	if((max_key != NULL &&  strcmp(tree->key, max_key) >= 0))
		return false;

	return invariant_helper(tree->left, min_key, tree->key) &&
		invariant_helper(tree->right, tree->key, max_key);

}
		
static void run_basic_tests(){

	printf("Running basic BST tests...\n");

	// Init a tree
	bst_node_t *tree;
	bst_init(&tree);
	assert(tree == NULL && "Tree should init to NULL");

	// Create mock symbol table payload data
	SymbolData data_int = {.type = Type_int, .is_mutable=true};
	SymbolData data_float = {.type = Type_double, .is_mutable = false};
	SymbolData out_data;

	// Basic insertion
	assert(bst_insert(&tree, "myVar", data_int) && "Succesful insert should return true");
	// Search for inserted key
	assert(bst_search(tree, "myVar", &out_data) && "Successful search should return true");
	// Check values of retrieved data
	assert(out_data.type == Type_int && "Retrieved type should be Type_int");
	assert(out_data.is_mutable == true && "Initialization status mismatch");

	// Search for non-existent key
	assert(!bst_search(tree, "missVar", &out_data) && "Failed search should return false");
	// Insert under duplicate key, should update
	assert(bst_insert(&tree, "myVar", data_float) && "Successful insert should return true");
	printf("nodes: %d\n", count_nodes(tree));
	assert(bst_search(tree, "myVar", &out_data) && "Successful search should return true");
	assert(out_data.type == Type_double && "Type should have updated to Type_double");
	assert(count_nodes(tree) == 1 && "Insert Should not create duplicate nodes");
	assert(count_key(tree, "myVar") == 1 && "Insert should not duplicate keys");

	// Clean up
	bst_free(&tree);
	assert(tree == NULL && "Tree root should be NULL after free");
	printf("Basic tests passed.\n");
}

static void run_duplicity_tests(){

	// Test 1, insert 4 nodes, then insert one duplicate check if it updates or duplicates
	printf("Duplicity test1:\n");

	// Init tree
	bst_node_t* tree;
	bst_init(&tree);
	assert(tree == NULL && "Tree should init to NULL");
	
	SymbolData data_int = {.type = Type_int, .is_mutable = true};
	SymbolData data_float = {.type = Type_double, .is_mutable = false};
	SymbolData out_data;

	// Insert a,b,c,d,e,f,g then insert b and check for duplicity
	assert(bst_insert(&tree, "a", data_int) && "Successful insert should return true");
	assert(bst_insert(&tree, "b", data_int) && "Successful insert should return true");
	assert(bst_insert(&tree, "c", data_int) && "Successful insert should return true");
	assert(bst_insert(&tree, "d", data_int) && "Successful insert should return true");
	assert(bst_insert(&tree, "e", data_int) && "Successful insert should return true");
	assert(bst_insert(&tree, "f", data_int) && "Successful insert should return true");
	assert(bst_insert(&tree, "g", data_int) && "Successful insert should return true");
	assert(count_nodes(tree) == 7 && "Tree should have 7 nodes");
	// Internal node dupe
	assert(bst_insert(&tree, "b", data_float) && "Successful insert should return true");
	assert(bst_search(tree, "b", &out_data) && "Successful search should return true");
	assert(count_nodes(tree) == 7 && "Tree should have 7 nodes");
	assert(count_key(tree, "b") == 1 && "Tree shouldn't have duplicate keys");
	assert(out_data.type == Type_double && "Type should have updated to Type_double");

	// Leaf nodes
	assert(bst_insert(&tree, "a", data_float) && "Successful insert should return true");
        assert(bst_search(tree, "a", &out_data) && "Successful search should return true");
        assert(count_nodes(tree) == 7 && "Tree should have 7 nodes");
        assert(count_key(tree, "a") == 1 && "Tree shouldn't have duplicate keys");
        assert(out_data.type == Type_double && "Type should have updated to Type_double");
	
	assert(bst_insert(&tree, "g", data_float) && "Succesful insert should return true");
        assert(bst_search(tree, "g", &out_data) && "Successful search should return true");
        assert(count_nodes(tree) == 7 && "Tree should have 7 nodes");
        assert(count_key(tree, "g") == 1 && "Tree shouldn't have duplicate keys");
        assert(out_data.type == Type_double && "Type should have updated to Type_double");

	bst_free(&tree);
	assert(tree == NULL && "Tree root should be NULL after free");
	printf("\tTest1 passed.\n");


	// Test 2, insert c,b,a to force LL rotation, then insert a and check for duplicity
	
	printf("Duplicity test2:\n");
	bst_init(&tree);
        assert(tree == NULL && "Tree should init to NULL");

        assert(bst_insert(&tree, "c", data_int) && "Succesful insert should return true");
        assert(bst_insert(&tree, "b", data_int) && "Succesful insert should return true");
        assert(bst_insert(&tree, "a", data_int) && "Succesful insert should return true");

	assert(count_nodes(tree) == 3 && "Tree should have 3 nodes");
	assert(strcmp(tree->key, "b") == 0 && "Tree root should be 'b'");
	assert(strcmp(tree->left->key, "a") == 0 && "Tree left child should be 'a'");
	assert(strcmp(tree->right->key, "c") == 0 && "Tree right child should be 'c'");
	assert(tree->height == 2 && "Tree height should be 2");
	assert(tree->left->height == 1 && "Tree left child height should be 1");
	assert(tree->right->height == 1 && "Tree right child height should be 1");

        assert(bst_insert(&tree, "a", data_float) && "Succesful insert should return true");

	assert(strcmp(tree->key, "b") == 0 && "Tree root should be 'b'");
	assert(tree->height == 2 && "Tree height should be 2");
	assert(bst_search(tree, "a", &out_data) && "Successful search should return true");
	assert(count_nodes(tree) == 3 && "Tree should have 3 nodes");
	assert(count_key(tree, "a") == 1 && "Tree shouldn't have duplicate keys");
	assert(out_data.type == Type_double && "Type should have updated to Type_double");
	

	bst_free(&tree);
	assert(tree == NULL && "Tree root should be NULL after free");
	printf("\tTest2 passed.\n");

	// Test 3, insert x 100 times with different data, then check for duplicates
	
	printf("Duplicity test3: \n");
	bst_init(&tree);
        assert(tree == NULL && "Tree should init to NULL");
	SymbolData data_types[6] = {
		{.type = Type_int, .is_mutable = true},
		{.type = Type_double, .is_mutable = false},
		{.type = Type_string, .is_mutable = true},
		{.type = Type_unit, .is_mutable = true},
		{.type = Type_none, .is_mutable = false},
		{.type = Type_bool, .is_mutable = false}
	};

	SymbolData last_data = data_types[0];
	
	// First insert of x
	assert(bst_insert(&tree, "x", data_int) && "Succesful insert should return true");

	for(int i = 0; i < 100; i++){
		assert(bst_insert(&tree, "x", data_types[i%6]) && "Succesful insert should return true");
		last_data = data_types[i%6];
	}

	assert(bst_search(tree, "x", &out_data) && "Successful search should return true");
	assert(count_nodes(tree) == 1 && "Tree should have 1 node");
        assert(count_key(tree, "x") == 1 && "Tree shouldn't have duplicate keys");
	assert(tree->height == 1 && "Tree should have height 1");
	assert(out_data.type == last_data.type && "Type should have updated to last_data.type");
	assert(out_data.is_mutable == last_data.is_mutable && "is_mutable should have updated to last_data.type");


	bst_free(&tree);
	assert(tree == NULL && "Tree root should be NULL after free");
        printf("\tTest3 passed.\n");

	printf("Basic Duplicity tests passed\n");
	return ;
}

static void run_rotation_tests(){
	printf("Running basic rotation tests...\n");
	
	printf("Rotation test - LL case:\n");

	        // Init tree
	        bst_node_t* tree;
                bst_init(&tree);
                assert(tree == NULL && "Tree should init to NULL");
                SymbolData data_int = {.type = Type_int, .is_mutable = true};
		SymbolData out_data;

		// Insert c,b,a - expected root = 'b', left = 'a', right = 'c', height = 2, node_count = 3
                assert(bst_insert(&tree, "c", data_int) && "Succesful insert should return true");
                assert(bst_insert(&tree, "b", data_int) && "Succesful insert should return true");
                assert(bst_insert(&tree, "a", data_int) && "Succesful insert should return true");
                assert(count_nodes(tree) == 3 && "Tree should have 3 nodes");
		
		assert(strcmp(tree->key, "b") == 0 && "Tree root key should be 'b'");
		assert(tree->height == 2 && "Tree height should be 2");

		assert(strcmp(tree->left->key, "a") == 0 && "Tree left child key should be 'a'");
		assert(strcmp(tree->right->key, "c") == 0 && "Tree right child key should be 'c'");

		assert(bst_search(tree, "b", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "a", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "c", &out_data) && "Successful search should return true");

		assert((tree->left->height)== 1 && "Child height should be 1");
		assert((tree->right->height)== 1 && "Child height should be 1");

		bst_free(&tree);
	        assert(tree == NULL && "Tree root should be NULL after free");
	        printf("\tTest passed.\n");

	printf("Rotation test - RR case:\n");

	        // Init tree
                bst_init(&tree);
                assert(tree == NULL && "Tree should init to NULL");

		// Insert a,b,c - expected root = 'b', left = 'a', right = 'c', height = 2, node_count = 3
                assert(bst_insert(&tree, "a", data_int) && "Succesful insert should return true");
                assert(bst_insert(&tree, "b", data_int) && "Succesful insert should return true");
                assert(bst_insert(&tree, "c", data_int) && "Succesful insert should return true");
                assert(count_nodes(tree) == 3 && "Tree should have 3 nodes");
		
		assert(strcmp(tree->key, "b") == 0 && "Tree root key should be 'b'");
		assert(tree->height == 2 && "Tree height should be 2");

		assert(strcmp(tree->left->key, "a") == 0 && "Tree left child key should be 'a'");
		assert(strcmp(tree->right->key, "c") == 0 && "Tree right child key should be 'c'");

		assert(bst_search(tree, "b", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "a", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "c", &out_data) && "Successful search should return true");

		assert((tree->left->height)== 1 && "Child height should be 1");
		assert((tree->right->height)== 1 && "Child height should be 1");

		bst_free(&tree);
	        assert(tree == NULL && "Tree root should be NULL after free");
	        printf("\tTest passed.\n");

	printf("Rotation test - LR case:\n");

	        // Init tree
                bst_init(&tree);
                assert(tree == NULL && "Tree should init to NULL");

		// Insert c,a,b - expected root = 'b', left = 'a', right = 'c', height = 2, node_count = 3
                assert(bst_insert(&tree, "c", data_int) && "Succesful insert should return true");
                assert(bst_insert(&tree, "a", data_int) && "Succesful insert should return true");
                assert(bst_insert(&tree, "b", data_int) && "Succesful insert should return true");
                assert(count_nodes(tree) == 3 && "Tree should have 3 nodes");
		
		assert(strcmp(tree->key, "b") == 0 && "Tree root key should be 'b'");
		assert(tree->height == 2 && "Tree height should be 2");

		assert(strcmp(tree->left->key, "a") == 0 && "Tree left child key should be 'a'");
		assert(strcmp(tree->right->key, "c") == 0 && "Tree right child key should be 'c'");

		assert(bst_search(tree, "b", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "a", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "c", &out_data) && "Successful search should return true");

		assert((tree->left->height)== 1 && "Child height should be 1");
		assert((tree->right->height)== 1 && "Child height should be 1");

		bst_free(&tree);
	        assert(tree == NULL && "Tree root should be NULL after free");
	        printf("\tTest passed.\n");
	
	printf("Rotation test - RL case:\n");

	        // Init tree
                bst_init(&tree);
                assert(tree == NULL && "Tree should init to NULL");

		// Insert a,c,b - expected root = 'b', left = 'a', right = 'c', height = 2, node_count = 3
                assert(bst_insert(&tree, "a", data_int) && "Succesful insert should return true");
                assert(bst_insert(&tree, "c", data_int) && "Succesful insert should return true");
                assert(bst_insert(&tree, "b", data_int) && "Succesful insert should return true");
                assert(count_nodes(tree) == 3 && "Tree should have 3 nodes");
		
		assert(strcmp(tree->key, "b") == 0 && "Tree root key should be 'b'");
		assert(tree->height == 2 && "Tree height should be 2");

		assert(strcmp(tree->left->key, "a") == 0 && "Tree left child key should be 'a'");
		assert(strcmp(tree->right->key, "c") == 0 && "Tree right child key should be 'c'");

		assert(bst_search(tree, "b", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "a", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "c", &out_data) && "Successful search should return true");

		assert((tree->left->height)== 1 && "Child height should be 1");
		assert((tree->right->height)== 1 && "Child height should be 1");

		bst_free(&tree);
	        assert(tree == NULL && "Tree root should be NULL after free");
	        printf("\tTest passed.\n");

	return;
}

static void run_invariance_tests(){
	printf("Running basic invariance tests...\n");
	
	printf("Invariance test1:\n");

	        // Init tree
	        bst_node_t* tree;
                bst_init(&tree);
                assert(tree == NULL && "Tree should init to NULL");
                SymbolData data_int = {.type = Type_int, .is_mutable = true};
		SymbolData out_data;

		//Test 1: Insert a - h and check invariance after each insertion
                assert(bst_insert(&tree, "a", data_int) && "Succesful insert should return true");
		assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
                assert(bst_insert(&tree, "b", data_int) && "Succesful insert should return true");
		assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
                assert(bst_insert(&tree, "c", data_int) && "Succesful insert should return true");
		assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
		assert(bst_insert(&tree, "d", data_int) && "Succesful insert should return true");
		assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
                assert(bst_insert(&tree, "e", data_int) && "Succesful insert should return true");
		assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
                assert(bst_insert(&tree, "f", data_int) && "Succesful insert should return true");
		assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
                assert(bst_insert(&tree, "g", data_int) && "Succesful insert should return true");
		assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
		// Insert a duplicate g
		assert(bst_insert(&tree, "g", data_int) && "Succesful insert should return true");
                assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
		assert(bst_insert(&tree, "h", data_int) && "Succesful insert should return true");
                assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");

	
                assert(count_nodes(tree) == 8 && "Tree should have 8 nodes");
		
		// Check that each key is unique
		assert(count_key(tree, "a") == 1 && "Key should be unique");
		assert(count_key(tree, "b") == 1 && "Key should be unique");
		assert(count_key(tree, "c") == 1 && "Key should be unique");
		assert(count_key(tree, "d") == 1 && "Key should be unique");
		assert(count_key(tree, "e") == 1 && "Key should be unique");
		assert(count_key(tree, "f") == 1 && "Key should be unique");
		assert(count_key(tree, "g") == 1 && "Key should be unique");
		assert(count_key(tree, "h") == 1 && "Key should be unique");

		// Make sure every key is searchable
		assert(bst_search(tree, "a", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "b", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "c", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "d", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "e", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "f", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "g", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "h", &out_data) && "Successful search should return true");

		bst_free(&tree);
	        assert(tree == NULL && "Tree root should be NULL after free");
	        printf("\tTest1 passed.\n");

	printf("Invariance test2:\n");

	        // Init tree
                bst_init(&tree);
                assert(tree == NULL && "Tree should init to NULL");

		//Test 2: Insert h - a and check invariance after each insertion
                assert(bst_insert(&tree, "h", data_int) && "Succesful insert should return true");
		assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
                assert(bst_insert(&tree, "g", data_int) && "Succesful insert should return true");
		assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
                assert(bst_insert(&tree, "f", data_int) && "Succesful insert should return true");
		assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
		assert(bst_insert(&tree, "e", data_int) && "Succesful insert should return true");
		assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
                assert(bst_insert(&tree, "d", data_int) && "Succesful insert should return true");
		assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
		// Insert a duplicate d
		assert(bst_insert(&tree, "d", data_int) && "Succesful insert should return true");
                assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
                assert(bst_insert(&tree, "c", data_int) && "Succesful insert should return true");
		assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
                assert(bst_insert(&tree, "b", data_int) && "Succesful insert should return true");
		assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
		assert(bst_insert(&tree, "a", data_int) && "Succesful insert should return true");
                assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");

                assert(count_nodes(tree) == 8 && "Tree should have 8 nodes");
		
		// Check that each key is unique
		assert(count_key(tree, "a") == 1 && "Key should be unique");
		assert(count_key(tree, "b") == 1 && "Key should be unique");
		assert(count_key(tree, "c") == 1 && "Key should be unique");
		assert(count_key(tree, "d") == 1 && "Key should be unique");
		assert(count_key(tree, "e") == 1 && "Key should be unique");
		assert(count_key(tree, "f") == 1 && "Key should be unique");
		assert(count_key(tree, "g") == 1 && "Key should be unique");
		assert(count_key(tree, "h") == 1 && "Key should be unique");

		// Make sure every key is searchable
		assert(bst_search(tree, "a", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "b", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "c", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "d", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "e", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "f", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "g", &out_data) && "Successful search should return true");
		assert(bst_search(tree, "h", &out_data) && "Successful search should return true");

		bst_free(&tree);
	        assert(tree == NULL && "Tree root should be NULL after free");
	        printf("\tTest2 passed.\n");

		// Test 3: Generate a tree of len between 500 and 5000 with random single char keys and check invariance
		printf("Invariance test3:\n");

		 // Init tree
                bst_init(&tree);
                assert(tree == NULL && "Tree should init to NULL");
		
		lcg_srand(420);
		char key[8];
		uint32_t i = 0;
		uint32_t n = 500 + lcg_rand() % 4501;
		bool seen[500] = {false};
		for(i = 0; i < n; i++){
			seen[generate_random_key(key, sizeof key)] = true;
			assert(bst_insert(&tree, key, data_int) && "Succesful insert should return true");
			assert(invariant_helper(tree, NULL, NULL) && "Invariance check failed");
		}
		int unique = 0;
		for(int cnt = 0; cnt < 500; cnt++){
			char probe[8];
			snprintf(probe, sizeof(probe), "k%03u", cnt);
			if(seen[cnt]){
				unique++;
				assert(count_key(tree, probe) == 1 && "Key must be unique");
				assert(bst_search(tree, probe, &out_data) && "Search should be successful");
			}
			else{
				assert(count_key(tree, probe) == 0 && "There should be no such key");
				assert(!bst_search(tree, probe, &out_data) && "There should be no such node");
			}
		}
		assert(count_nodes(tree) == unique && "Each node should have a unique key");

		bst_free(&tree);
	        assert(tree == NULL && "Tree root should be NULL after free");
	        printf("\tTest3 passed.\n");





	return;
}

static void run_search_args_edge_cases(){
	
	printf("Testing Search and argument edge cases.\n");
	bst_node_t* tree;
        bst_init(&tree);
        assert(tree == NULL && "Tree should init to NULL");
        SymbolData data_int = {.type = Type_int, .is_mutable = true};
        SymbolData out_data;

	assert(bst_insert(&tree, "x", data_int) && "Succesful insert should return true");	
	assert(!bst_search(NULL, "x", &out_data) && "Search inside of NULL should return false");
	assert(bst_search(tree, "x", NULL) && "Should run and not crash");

	bst_node_t* empty_tree;
	bst_init(&empty_tree);
	assert(!bst_search(empty_tree, "x", &out_data) && "Shouldn't find key in empty tree");
	assert(!bst_search(tree, NULL, &out_data) && "Search with NULL key should return false");
	
	assert(!bst_insert(NULL, "x", data_int) && "Shouldn't be able to insert to NULL");
	assert(!bst_insert(&tree, NULL, data_int) && "Shouldn't be able to insert NULL to tree");

	bst_free(&tree);
        assert(tree == NULL && "Tree root should be NULL after free");
	bst_free(&empty_tree);
        assert(empty_tree == NULL && "Tree root should be NULL after free");
	printf("\tSuccess\n");
}

static void run_key_owner_test(){
	printf("Testing key ownership.\n");
        bst_node_t* tree;
        bst_init(&tree);
        assert(tree == NULL && "Tree should init to NULL");
        SymbolData data_int = {.type = Type_int, .is_mutable = true};
        SymbolData out_data;
	
	char key[] = "alpha";
	assert(bst_insert(&tree, key, data_int) && "Succesful insert should return true");
	strcpy(key, "beta");
	assert(bst_search(tree, "alpha", &out_data) && "Successful search should return true");
	assert(!bst_search(tree, "beta", &out_data) && "Unsuccessful search should return false");

	bst_free(&tree);
	assert(tree == NULL && "Tree root should be NULL after free");

	printf("\tSuccess\n");
}

static void run_free_init_edge_cases(){
	printf("Testing init and free edge cases\n");
	bst_free(NULL);
	bst_node_t *empty_tree;
	bst_init(&empty_tree);
	bst_free(&empty_tree);
	assert(empty_tree == NULL && "Empty tree should remain NULL");
	bst_init(NULL);
	
	bst_node_t *tree;
	bst_init(&tree);
        assert(tree == NULL && "Tree should init to NULL");


	bst_free(&tree);
	bst_free(&tree);

	bst_init(&tree);
        assert(tree == NULL && "Tree should init to NULL");
	SymbolData data_int = {.type = Type_int, .is_mutable = true};
	assert(bst_insert(&tree, "x", data_int) && "Succesful insert should return true");
	bst_free(&tree);
        assert(tree == NULL && "Tree root should be NULL after free");

	printf("\tSuccess\n");
	
}

int main(){
	run_basic_tests();
	run_duplicity_tests();
	run_rotation_tests();
	run_invariance_tests();
	run_search_args_edge_cases();
	run_key_owner_test();
	run_free_init_edge_cases();
	return 0;
}

