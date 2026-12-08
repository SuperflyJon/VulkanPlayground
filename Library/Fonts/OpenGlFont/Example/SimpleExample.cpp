#include "GLFW helper.h"
#include "..\OGLFontRenderer.h"
#include "..\..\TypeSetter.h"
#include "..\..\..\Utils\ConUtil.h"
#include <iostream>

int main()
{
	ConUtils::EnableUnicodeConsoleOutput();

	const int windowWidth = 400, windowHeight = 500;
	const int textHeight = 250;

	OpenGL2DFont bmf("arial", 24, windowWidth, windowHeight);

	TypeSetter printer;
	printer.SwapY();
	printer.SetVerticalAlignment(VerticalAlignment::Up);

	auto RenderFun = [&bmf, &printer, textHeight](GLFW& glfw, int width, int height)
		{
			static bool printChange = false;
			if (glfw.KeyPressed(GLFW_KEY_SPACE))
			{
				std::cout << "Space pressed\n";
				printChange = !printChange;
				glfw.SetNeedsRedraw();
			}
			
			if (!glfw.NeedsRedraw())
				return;
				
			std::cout << "Redraw!\n";

			printer.Init(10, 10, width - 20, height);

			if (printChange)
			{
				printer.PrintStringInternal(bmf, U"Text change test\n", glm::vec3(1.0f, 0.0f, 1.0f), 1.0f);
			}
			else
			{
				std::vector<std::u32string> strings = {
					U"1 Test",
					U"2 T𠀎ഡða",
					U"3 Another string",
					U"4 Σὲ γνωρίζω ἀπὸ τὴν κόψη"
				};
				for (auto string : strings)
					printer.PrintStringInternal(bmf, string + U"\n", glm::vec3(1.0f, 1.0f, 1.0f), 1.0f);
			}

			bool redraw, recreate;
			ProcessAllPrints({ &printer }, &redraw, &recreate);

//			if (redraw)
//				std::cout << "!! Redraw required\n";
			if (recreate)
				std::cout << "!! Recreate required\n";

			glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
			bmf.RenderText(recreate);
		};

	return GLFW(windowWidth, windowHeight).RunLoop(RenderFun);
}
