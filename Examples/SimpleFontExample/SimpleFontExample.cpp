#include <VulkanPlayground\Includes.h>
#include <VulkanPlayground\TextHelper.h>

int main()
{
	class HelloWorldApp : public VulkanApplication
	{
	public:
		TypeSetter printer{0, 100, 200, 100};

		void AppUpdateScene(VulkanSystem& system, const FPSTimer& frameTime) override
		{
			GetTextHelper()->PrintString(printer, U"Hello, World!");
		}
	} app;

	WindowSystem::RunWindowed(200, 100, "Hello World!", app);
}
