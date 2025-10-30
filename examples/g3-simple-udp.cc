/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */

// This is a simple NS-3 simulation script for G3-PLC stack (Physical to Transport layers).
// It creates two nodes connected via a PLC channel, with no interference or errors.
// Node 1 sends a UDP "question" message to Node 2, and Node 2 responds with a "response".
// Uses PLC for PHY, PLC's ARQ MAC (CSMA/CA with ARQ, similar to 802.15.4 for simplicity), 6LoWPAN for IPv6 adaptation,
// IPv6 with AODV routing, and UDP for transport.
// No application layer (DLMS/COSEM) is included.

// Run with: ./ns3 run g3-simple-udp

#include <ns3/core-module.h>
#include <ns3/network-module.h>
#include <ns3/internet-module.h>
#include <ns3/sixlowpan-module.h>
#include <ns3/aodv-module.h>
#include <ns3/applications-module.h>
#include <ns3/plc.h>

using namespace ns3;

int
main(int argc, char *argv[]) {
  // Step 1: Enable logging for debugging
  LogComponentEnable("UdpEchoClientApplication", LOG_LEVEL_INFO);
  LogComponentEnable("UdpEchoServerApplication", LOG_LEVEL_INFO);

  // Step 2: Define the spectrum model for G3-PLC (CENELEC A band: 35-91 kHz, 36 subcarriers)
  PLC_SpectrumModelHelper smHelper;
  Ptr<const SpectrumModel> sm = smHelper.GetG3SpectrumModel();

  // Step 3: Create TX PSD (Power Spectral Density) - set to a constant value with no noise for perfect transmission
  Ptr<SpectrumValue> txPsd = Create<SpectrumValue>(sm);
  (*txPsd) = 1e-8;  // -50 dBm/Hz, sufficient for simulation without errors

  // Step 4: Create cable type (e.g., NAYY150SE for house cable, as in User Guide examples)
  Ptr<PLC_Cable> cable = CreateObject<PLC_NAYY150SE_Cable>(sm);

  // Step 5: Create two PLC nodes
  Ptr<PLC_Node> node1 = CreateObject<PLC_Node>();
  Ptr<PLC_Node> node2 = CreateObject<PLC_Node>();
  node1->SetPosition(0, 0, 0);
  node2->SetPosition(10, 0, 0);  // Simple linear topology (10 meters)
  node1->SetName("Node1");
  node2->SetName("Node2");

  // Step 6: Create PLC_NodeList
  PLC_NodeList plc_nodes;
  plc_nodes.push_back(node1);
  plc_nodes.push_back(node2);

  // Link nodes with cable
  CreateObject<PLC_Line>(cable, node1, node2);

  // Step 7: Use PLC_ChannelHelper for channel creation
  PLC_ChannelHelper channelHelper(sm);
  channelHelper.Install(plc_nodes);
  Ptr<PLC_Channel> channel = channelHelper.GetChannel();

  // Step 8: Create outlets with constant impedance (no variations for perfect channel)
  Ptr<PLC_ConstImpedance> imp = CreateObject<PLC_ConstImpedance>(sm, PLC_Value(50, 0));  // 50 Ohms
  Ptr<PLC_Outlet> outlet1 = CreateObject<PLC_Outlet>(node1, imp);
  Ptr<PLC_Outlet> outlet2 = CreateObject<PLC_Outlet>(node2, imp);

  // Set node impedances (as in plc-2Devices-IPv4-SG-OnOff.cc)
  node1->SetImpedance(CreateObject<PLC_ConstImpedance>(sm, PLC_Value(250, 0)));
  node2->SetImpedance(CreateObject<PLC_ConstImpedance>(sm, PLC_Value(250, 0)));

  // Step 9: Use PLC_NetDeviceHelper to create and configure NetDevices, PHYs, and MACs
  PLC_NetDeviceHelper deviceHelper(sm, txPsd, plc_nodes);
  deviceHelper.DefinePhyType(PLC_InformationRatePhy::GetTypeId());
  deviceHelper.DefineMacType(PLC_ArqMac::GetTypeId());

  // Set noise floor to very low for no errors (perfect reception)
  Ptr<SpectrumValue> noiseFloor = Create<SpectrumValue>(sm);
  (*noiseFloor) = 1e-20;  // Extremely low noise
  deviceHelper.SetNoiseFloor(noiseFloor);

  // Set Tx/Rx impedances (as in plc-2Devices-IPv4-SG-OnOff.cc)
  deviceHelper.SetTxImpedance(CreateObject<PLC_ConstImpedance>(sm, PLC_Value(40, 0)));
  deviceHelper.SetRxImpedance(CreateObject<PLC_ConstImpedance>(sm, PLC_Value(100, 0)));

  // Set modulation and coding scheme for G3 (BPSK 1/2 as example, no errors)
  ModulationAndCodingScheme mcs(BPSK_1_2, 0);
  deviceHelper.SetHeaderModulationAndCodingScheme(mcs);
  deviceHelper.SetPayloadModulationAndCodingScheme(mcs);

  // Setup the helper (creates NetDevices, PHYs, MACs, and associates with NS-3 nodes)
  deviceHelper.Setup();

  // Get NS-3 nodes and NetDevices
  NodeContainer ns3nodes = deviceHelper.GetNS3Nodes();
  NetDeviceContainer devices = deviceHelper.GetNetDevices();

  // Step 10: Explicitly create interfaces for each PHY using outlets (necessary, as not handled by helper)
  Ptr<PLC_NetDevice> dev1 = DynamicCast<PLC_NetDevice>(devices.Get(0));
  Ptr<PLC_NetDevice> dev2 = DynamicCast<PLC_NetDevice>(devices.Get(1));
  DynamicCast<PLC_InformationRatePhy>(dev1->GetPhy())->CreateInterfaces(outlet1, txPsd);
  DynamicCast<PLC_InformationRatePhy>(dev2->GetPhy())->CreateInterfaces(outlet2, txPsd);

  // Step 11: Calculate channels (as in other examples)
  channel->InitTransmissionChannels();
  channel->CalcTransmissionChannels();

  // Step 12: Install 6LoWPAN adaptation layer
  SixLowPanHelper sixlowpan;
  devices = sixlowpan.Install(devices);

  // Step 13: Install Internet stack with IPv6 and AODV routing
  InternetStackHelper internet;
  AodvHelper aodv;  // AODV for routing
  internet.SetRoutingHelper(aodv);
  internet.Install(ns3nodes);

  // Assign IPv6 addresses (link-local for simplicity)
  Ipv6AddressHelper ipv6;
  ipv6.SetBase(Ipv6Address("2001:db8::"), Ipv6Prefix(64));
  Ipv6InterfaceContainer interfaces = ipv6.Assign(devices);

  // Step 14: Set up UDP echo server on Node 2 (responds to messages)
  UdpEchoServerHelper server(9);  // Port 9
  ApplicationContainer apps = server.Install(ns3nodes.Get(1));
  apps.Start(Seconds(1.0));  // Start at t=1s
  apps.Stop(Seconds(10.0)); // Stop at t=10s

  // Step 15: Set up UDP echo client on Node 1 (sends "question" and waits for "response")
  UdpEchoClientHelper client(interfaces.GetAddress(1, 1), 9);  // Address of Node 2
  client.SetAttribute("MaxPackets", UintegerValue(1));  // Send 1 packet (question)
  client.SetAttribute("Interval", TimeValue(Seconds(1.0)));
  client.SetAttribute("PacketSize", UintegerValue(1024));  // Arbitrary size
  apps = client.Install(ns3nodes.Get(0));
  apps.Start(Seconds(2.0));  // Send question at t=2s

  // Step 16: Simulate response: Node 2 echoes back, simulating question/response
  // (UDP echo automatically responds, so second message is the response)

  // Step 17: Run simulation for 10 seconds
  Simulator::Stop(Seconds(10.0));
  Simulator::Run();
  Simulator::Destroy();

  return 0;
}