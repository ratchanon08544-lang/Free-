local Players = game:GetService("Players")
local RunService = game:GetService("RunService")
local Workspace = game:GetService("Workspace")

local LocalPlayer = Players.LocalPlayer

-- โหลด Rayfield UI
local Rayfield = loadstring(game:HttpGet("https://sirius.menu/rayfield"))()

local Window = Rayfield:CreateWindow({
	Name = "Hood Side | Vehicle Control",
	LoadingTitle = "Hood Side Script",
	LoadingSubtitle = "Rayfield UI • Delta Ready",
	ConfigurationSaving = {
		Enabled = false
	},
	KeySystem = false
})

local MainTab = Window:CreateTab("Main", 4483362458)

-- ตัวแปรสถานะ
local SelectedPlayerName = nil
local SavedVehicle = nil
local OrbitEnabled = false
local OrbitSpeed = 100 -- ค่าเริ่มต้น 100 (ช่วง 1 - 100)
local OrbitAngle = 0

-- ฟังก์ชันหาโมเดลรถจาก Part ที่นั่งอยู่
local function getVehicleFromSeat(seat)
	if not seat then return nil end
	local current = seat.Parent
	while current and current ~= Workspace do
		if current:IsA("Model") and current.PrimaryPart then
			return current
		end
		current = current.Parent
	end
	if seat.Parent and seat.Parent:IsA("Model") then
		return seat.Parent
	end
	return nil
end

-- ฟังก์ชันเชฟรถที่กำลังนั่งอยู่
local function saveCurrentVehicle()
	local char = LocalPlayer.Character
	local hum = char and char:FindFirstChildOfClass("Humanoid")
	if hum and hum.SeatPart then
		local veh = getVehicleFromSeat(hum.SeatPart)
		if veh then
			if not veh.PrimaryPart then
				local base = veh:FindFirstChildWhichIsA("BasePart", true)
				if base then
					veh.PrimaryPart = base
				end
			end
			SavedVehicle = veh
			Rayfield:Notify({
				Title = "เชฟรถสำเร็จ",
				Content = "บันทึกรถเรียบร้อย: " .. veh.Name,
				Duration = 4
			})
			return true
		end
	end

	Rayfield:Notify({
		Title = "ไม่พบรถที่กำลังนั่ง",
		Content = "กรุณานั่งบนเบาะรถก่อนกดเชฟรถ",
		Duration = 4
	})
	return false
end

-- ฟังก์ชันตั้งค่าการชนของรถ (ทะลุตัวเรา แต่ไม่ทะลุคนอื่น)
local function applyCollisionRules(vehicle, protectSelf)
	if not vehicle then return end
	local myChar = LocalPlayer.Character

	for _, part in ipairs(vehicle:GetDescendants()) do
		if part:IsA("BasePart") then
			-- ทำให้รถชนวัตถุ/ผู้เล่นอื่นได้ตามปกติ
			part.CanCollide = true

			-- สร้าง NoCollisionConstraint กับตัวเรา เพื่อไม่ให้รถผลัก/ทะลุตัวเรา
			if protectSelf and myChar then
				for _, charPart in ipairs(myChar:GetDescendants()) do
					if charPart:IsA("BasePart") then
						local constraintName = "NoCol_" .. charPart.Name .. "_" .. part.Name
						if not part:FindFirstChild(constraintName) then
							local ncc = Instance.new("NoCollisionConstraint")
							ncc.Name = constraintName
							ncc.Part0 = part
							ncc.Part1 = charPart
							ncc.Parent = part
						end
					end
				end
			else
				for _, child in ipairs(part:GetChildren()) do
					if child:IsA("NoCollisionConstraint") and string.find(child.Name, "^NoCol_") then
						child:Destroy()
					end
				end
			end
		end
	end
end

-- ฟังก์ชันวาร์ปรถไปชนเป้าหมายทางด้านขวา
local function flingTargetRight(targetPlayer)
	if not SavedVehicle or not SavedVehicle.Parent then
		Rayfield:Notify({
			Title = "ยังไม่ได้เชฟรถ",
			Content = "กรุณานั่งรถแล้วกดเชฟรถก่อน",
			Duration = 4
		})
		return
	end

	local targetChar = targetPlayer and targetPlayer.Character
	local targetHRP = targetChar and targetChar:FindFirstChild("HumanoidRootPart")
	local mainPart = SavedVehicle.PrimaryPart or SavedVehicle:FindFirstChildWhichIsA("BasePart", true)

	if not targetHRP or not mainPart then
		Rayfield:Notify({
			Title = "ผิดพลาด",
			Content = "ไม่พบตำแหน่งผู้เล่นเป้าหมายหรือชิ้นส่วนรถ",
			Duration = 3
		})
		return
	end

	-- ปิดการชนกับตัวเรา แต่เปิดชนคนอื่น
	applyCollisionRules(SavedVehicle, true)

	-- ตำแหน่งด้านขวาของผู้เล่นเป้าหมาย (RightVector)
	local rightOffset = targetHRP.CFrame.RightVector * 5
	local targetCFrame = CFrame.lookAt(targetHRP.Position + rightOffset, targetHRP.Position)

	pcall(function()
		for _, part in ipairs(SavedVehicle:GetDescendants()) do
			if part:IsA("BasePart") then
				part.AssemblyLinearVelocity = Vector3.zero
				part.AssemblyAngularVelocity = Vector3.zero
			end
		end

		SavedVehicle:PivotTo(targetCFrame)

		-- ใส่แรงพุ่งเข้าหาผู้เล่นเพื่อให้กระเด็น
		local pushDir = (targetHRP.Position - mainPart.Position).Unit
		for _, part in ipairs(SavedVehicle:GetDescendants()) do
			if part:IsA("BasePart") and not part.Anchored then
				part.AssemblyLinearVelocity = (pushDir + Vector3.new(0, 0.35, 0)) * 140
				part.AssemblyAngularVelocity = Vector3.new(0, 25, 0)
			end
		end
	end)

	Rayfield:Notify({
		Title = "วาร์ปรถชนแล้ว",
		Content = "พุ่งชนด้านขวาของ " .. targetPlayer.DisplayName,
		Duration = 3
	})
end

-- ฟังก์ชันรายชื่อผู้เล่นในแมพ
local function getPlayerList()
	local list = {}
	for _, plr in ipairs(Players:GetPlayers()) do
		if plr ~= LocalPlayer then
			table.insert(list, plr.Name)
		end
	end
	table.sort(list)
	return list
end

-- 1. เลือกผู้เล่นที่มีในแมพ
local PlayerDropdown = MainTab:CreateDropdown({
	Name = "1. เลือกผู้เล่นในแมพ",
	Options = getPlayerList(),
	CurrentOption = {},
	MultipleOptions = false,
	Flag = "SelectedPlayerDropdown",
	Callback = function(Option)
		SelectedPlayerName = Option[1]
	end
})

MainTab:CreateButton({
	Name = "รีเฟรชรายชื่อผู้เล่น",
	Callback = function()
		local updated = getPlayerList()
		PlayerDropdown:Refresh(updated, true)
		Rayfield:Notify({
			Title = "อัปเดตรายชื่อแล้ว",
			Content = "พบผู้เล่นอื่น " .. tostring(#updated) .. " คน",
			Duration = 3
		})
	end
})

-- อัปเดตรายชื่ออัตโนมัติเมื่อมีคนเข้า/ออก
Players.PlayerAdded:Connect(function()
	PlayerDropdown:Refresh(getPlayerList(), true)
end)

Players.PlayerRemoving:Connect(function(plr)
	if SelectedPlayerName == plr.Name then
		SelectedPlayerName = nil
	end
	PlayerDropdown:Refresh(getPlayerList(), true)
end)

-- 2. เชฟรถ + แจ้งเตือน + วาร์ปรถไปชนด้านขวาผู้เล่นที่เลือก
MainTab:CreateButton({
	Name = "2. เชฟรถปัจจุบัน (นั่งรถก่อนกด)",
	Callback = function()
		saveCurrentVehicle()
	end
})

MainTab:CreateButton({
	Name = "วาร์ปรถชนด้านขวาผู้เล่นที่เลือก",
	Callback = function()
		if not SelectedPlayerName then
			Rayfield:Notify({
				Title = "ยังไม่ได้เลือกผู้เล่น",
				Content = "กรุณาเลือกผู้เล่นจากข้อ 1 ก่อน",
				Duration = 3
			})
			return
		end
		local targetPlr = Players:FindFirstChild(SelectedPlayerName)
		if not targetPlr then
			Rayfield:Notify({
				Title = "ไม่พบผู้เล่น",
				Content = "ผู้เล่นอาจออกจากเกมไปแล้ว",
				Duration = 3
			})
			return
		end
		flingTargetRight(targetPlr)
	end
})

-- 3. ปิดล้อมตัวเรา + ทะลุตัวเราแต่ไม่ทะลุคนอื่น + หมุนตามเข็มนาฬิกา (1-100)
MainTab:CreateToggle({
	Name = "3. รถปิดล้อมตัวเรา & หมุนตามเข็มนาฬิกา",
	CurrentValue = false,
	Flag = "OrbitToggle",
	Callback = function(Value)
		if Value then
			if not SavedVehicle or not SavedVehicle.Parent then
				local ok = saveCurrentVehicle()
				if not ok then
					OrbitEnabled = false
					return
				end
			end
			applyCollisionRules(SavedVehicle, true)
			OrbitEnabled = true
			Rayfield:Notify({
				Title = "เปิดโหมดป้องกัน/หมุนรถ",
				Content = "รถจะทะลุตัวคุณ แต่ชนผู้เล่นอื่นได้",
				Duration = 3
			})
		else
			OrbitEnabled = false
			if SavedVehicle and SavedVehicle.Parent then
				applyCollisionRules(SavedVehicle, false)
			end
		end
	end
})

MainTab:CreateSlider({
	Name = "ความเร็วหมุนตามเข็มนาฬิกา (1 - 100)",
	Range = {1, 100},
	Increment = 1,
	Suffix = "",
	CurrentValue = 100,
	Flag = "OrbitSpeedSlider",
	Callback = function(Value)
		OrbitSpeed = Value
	end
})

-- ลูปหมุนรถล้อมรอบตัวเราตามเข็มนาฬิกา (มองจากด้านบนลงมา)
RunService.Heartbeat:Connect(function(dt)
	if not OrbitEnabled then return end
	if not SavedVehicle or not SavedVehicle.Parent then
		OrbitEnabled = false
		return
	end

	local char = LocalPlayer.Character
	local hrp = char and char:FindFirstChild("HumanoidRootPart")
	if not hrp then return end

	-- หมุนตามเข็มนาฬิกาเมื่อมองจากด้านบน (มุมลดลงตามเวลา)
	local angularSpeed = math.rad(OrbitSpeed * 12)
	OrbitAngle = (OrbitAngle - angularSpeed * dt) % (math.pi * 2)

	local radius = 6.5
	local offsetX = math.cos(OrbitAngle) * radius
	local offsetZ = math.sin(OrbitAngle) * radius
	local centerPos = hrp.Position + Vector3.new(offsetX, 0, offsetZ)

	-- ให้รถหันหน้าไปตามทิศทางหมุนตามเข็มนาฬิกา
	local tangentDir = Vector3.new(math.sin(OrbitAngle), 0, -math.cos(OrbitAngle))
	local targetCF = CFrame.lookAt(centerPos, centerPos + tangentDir)

	pcall(function()
		for _, part in ipairs(SavedVehicle:GetDescendants()) do
			if part:IsA("BasePart") then
				part.AssemblyLinearVelocity = Vector3.zero
				part.AssemblyAngularVelocity = Vector3.zero
			end
		end
		SavedVehicle:PivotTo(targetCF)
	end)
end)
