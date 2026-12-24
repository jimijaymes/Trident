#include "../TridentPlugin.cpp"
#include <iostream>
int main() {
 juce::ScopedJuceInitialiser_GUI gui;
 Trident processor;
 auto set = [&](juce::String key,float v) {
   auto* p=processor.state.getParameter(key);
   if(p==nullptr) throw std::runtime_error("Missing control "+key.toStdString());
   p->setValueNotifyingHost(p->convertTo0to1(v));
 };
 for(int i=0;i<3;++i){
   set(id(i,"Pedal on"),1);
   set(id(i,"Pedal type"),i==1?0:1);
   set(id(i,"Pedal open"),i==1?1:0);
   set(id(i,"Black mode"),i==2?2:1);
 }
 set(id(1,"Boost"),1);set(id(2,"Boutique voice"),1);
 set("Console EQ",1);set("Console iron",1);set("Console HP",2);
 std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
 editor->setSize(1480,1120);
 auto image=editor->createComponentSnapshot(editor->getLocalBounds(),true,1.0f);
 auto file=juce::File::getCurrentWorkingDirectory().getChildFile("TRIDENT-0.1.14-actual.png");
 file.deleteFile();
 juce::FileOutputStream stream(file);
 if(!stream.openedOk()||!juce::PNGImageFormat().writeImageToStream(image,stream))return 1;
 stream.flush();
 std::cout<<"Rendered "<<image.getWidth()<<" x "<<image.getHeight()<<"\n";
 return 0;
}
