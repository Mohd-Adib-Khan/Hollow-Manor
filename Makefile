.PHONY: clean All

All:
	@echo "==========Building project:[ DungeonGame - Debug ]----------"
	@"$(MAKE)" -f  "DungeonGame.mk"
clean:
	@echo "==========Cleaning project:[ DungeonGame - Debug ]----------"
	@"$(MAKE)" -f  "DungeonGame.mk" clean
