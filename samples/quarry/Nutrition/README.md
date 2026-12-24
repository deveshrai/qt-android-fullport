# Nutrition

Log meals in plain words and see what they add up to. A Qt Quick port of PeroxIDE's
[nutrition-tracker](https://github.com/deveshrai/perox-tools/tree/main/examples/nutrition-tracker):
a light design with a navigation rail (a bar along the bottom on a phone).

- **A meal in your own words**: "two scrambled eggs, a slice of sourdough with butter and a
  flat white", or a dish, "chicken caesar salad and a coke". It becomes ingredients with
  amounts and units, each editable, with calories, macros and glycemic load.
- **Built in, or with AI**: the parser and food database work offline (`nutrition.cpp`,
  `data/foods.txt`: about 120 foods, USDA values per 100 g, typical GI and portions;
  `data/recipes.txt`: 30 dishes and their usual names, such as "spag bol"). With a language
  model on your network (Ollama, or an OpenAI-compatible server), *Ask the AI* understands
  dishes the database doesn't know and estimates them. It always says which it used.
- **A Nutrition Facts label** for the meal being logged, with % Daily Values.
- **Today**: a calorie ring, protein, carbs, fat and fibre against your goals, the day's
  glycemic load and average GI, and each meal's foods with their own GL.
- **History**: 7 or 30 days of calories against the goal, average macros, days on target,
  weight.
- **Meal plan**: a week from the recipe book; *Fill the empty slots* picks dishes near each
  meal's share of your goal; *Log today's plan*.
- **Foods**: the database, searchable, and barcode lookup with Open Food Facts.
- **Goals**: calories, the macro split, goal weight, the AI's server and model, with a
  connection test.

The diary is JSON in the app's data folder; the first start has two weeks of sample meals.

    appNutrition --page history                              # open on a page
    appNutrition --understand "spag bol and a glass of red"  # print what it understands

Its Qt Widgets twin: [NutritionWidgets](../NutritionWidgets).

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
